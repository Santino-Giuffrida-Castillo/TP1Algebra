#include "raylib.h"
#include <vector>
#include <cmath>
#include <string>
using namespace std;

//esto para que haya una tolerancia de distancia entre las lineas en el chequeo de si se tocan
//epsilon, decir el tipo
const float TOUCH_TOLERANCE = 5.0f;

struct Segment
{
    Vector2 startPoint;
    Vector2 endPoint;
};

struct Quadrilateral
{
    Vector2 vertices[4];
};

//Hago que me devuelva un vector entre 2 puntos
Vector2 vectorBetween(Vector2 fromPoint, Vector2 toPoint)
{
    Vector2 result;
    result.x = toPoint.x - fromPoint.x;
    result.y = toPoint.y - fromPoint.y;
    return result;
}


float dotProduct(Vector2 firstVector, Vector2 secondVector)
{
    return firstVector.x * secondVector.x + firstVector.y * secondVector.y;
}

// Devuelve > 0 si secondVector está a la izquierda de firstVector,
// < 0 si está a la derecha, y 0 si son paralelos. Es basicamente un producto punto pero con resta
// Es lo mismo que el producto punto solo que en vez de coseno es seno
float dotProductPerp(Vector2 firstVector, Vector2 secondVector)
{
    return firstVector.x * secondVector.y - firstVector.y * secondVector.x;
}

//me devuelve un punto que esta sobre el segmento, usando una interpolacion lineal (lerp) (%)
Vector2 getPointAtPosition(Segment segment, float position)
{
    Vector2 direction = vectorBetween(segment.startPoint, segment.endPoint);

    Vector2 result;
    result.x = segment.startPoint.x + position * direction.x;
    result.y = segment.startPoint.y + position * direction.y;
    return result;
}

//Saco la magnitud de un vector
float distanceBetween(Vector2 firstPoint, Vector2 secondPoint)
{
    //vector que tiene la diferencia en x e y 
    Vector2 difference = vectorBetween(firstPoint, secondPoint);
    //le hago la raiz cuadrada porque me devuelve x e y elevados al cuadrado
    return sqrtf(dotProduct(difference, difference));
}

// Distancia de un punto a la parte mas cercana del segmento
float distanceToSegment(Vector2 point, Segment segment)
{
    Vector2 direction = vectorBetween(segment.startPoint, segment.endPoint);

    Vector2 startToPoint = vectorBetween(segment.startPoint, point);
    //largo del segmento (elevado al cuadrado) porque lo vamos a usar mas abajo para hacer la division
    float lengthSquared = dotProduct(direction, direction);

    //chequeo si la distancia es 0 porque son el mismo punto
    if (lengthSquared == 0)
    {
        return distanceBetween(point, segment.startPoint);
    }

    // Calculamos la posicion con producto punto / el largo del segmento al cuadrado (en vez de dividirlo normal y hacer la raiz cuadrada)
    //la posicion es un porcentaje ya que representa en que parte del segmento "cae" la proyeccion del punto 
    float position = dotProduct(startToPoint, direction) / lengthSquared;
    if (position < 0)
    {
        position = 0;
    }
    if (position > 1)
    {
        position = 1;
    }
    //punto mas cercano del segmento 
    Vector2 closestPoint = getPointAtPosition(segment, position);
   
    return distanceBetween(point, closestPoint);
}

// Chequeo que los segmentos choquen (o esten ahi nomas) y si es asi lo guardo
bool getIntersection(Segment firstSegment, Segment secondSegment, Vector2& intersectionPoint)
{
    Vector2 firstDirection = vectorBetween(firstSegment.startPoint, firstSegment.endPoint);

    Vector2 secondDirection = vectorBetween(secondSegment.startPoint, secondSegment.endPoint);
    
    //para chequear si se cruzan realmente
    float denominator = dotProductPerp(firstDirection, secondDirection);
    // chequea si son paralelos y de no dividir por 0
    if (fabsf(denominator) < 0.0001f)
    {
        return false;
    }

    // Saco el punto de partida y donde chochan

    Vector2 startToStart = vectorBetween(firstSegment.startPoint, secondSegment.startPoint);
    // sacamos otra vez el porcentaje, el denominador lo unico que hace es normalizarlo
    float colPos = dotProductPerp(startToStart, secondDirection) / denominator; 
    //calculo el lugar donde chocan o mas cerca estan de chocar 
    Vector2 meetingPoint = getPointAtPosition(firstSegment, colPos);

    // aca chequeo, si esa distancia que tienen es mayor a la tolerancia 
    if (distanceToSegment(meetingPoint, firstSegment) > TOUCH_TOLERANCE)
    {
        return false;
    }
    if (distanceToSegment(meetingPoint, secondSegment) > TOUCH_TOLERANCE)
    {
        return false;
    }

    intersectionPoint = meetingPoint;
    return true;
}

float calculateArea(Quadrilateral& quadrilateral)
{
    float sum = 0;
    for (int currentIndex = 0; currentIndex < 4; currentIndex++)
    {
        int nextIndex = (currentIndex + 1) % 4; 
        Vector2 currentVertex = quadrilateral.vertices[currentIndex];
        Vector2 nextVertex = quadrilateral.vertices[nextIndex];

        sum += dotProductPerp(currentVertex, nextVertex);
    }
    return fabsf(sum) / 2.0f;
    //Formulita (Xn * Yn+1 - Xn+1*Yn) + N veces lo anterior / 2
    //https://en-wikipedia-org.translate.goog/wiki/Shoelace_formula?_x_tr_sl=en&_x_tr_tl=es&_x_tr_hl=es&_x_tr_pto=tc
}

//nos importa solo el signo que retorna, chequeo si el punto esta a la arriba o abajo
float getSideOfLine(Vector2 lineStart, Vector2 lineEnd, Vector2 testPoint)
{
    // tiramos un vector que va desde el principio de la linea al final
    Vector2 lineDirection = vectorBetween(lineStart, lineEnd);
    //otro que va desde el principio de la linea hasta el punto que queremos chequear
    Vector2 startToTestPoint = vectorBetween(lineStart, testPoint);

    return dotProductPerp(lineDirection, startToTestPoint);
}
//pregunto si se cruzan
bool segmentsCross(Segment firstSegment, Segment secondSegment)
{
    //pregunto por el inicio del segundo segmento
    float side1 = getSideOfLine(firstSegment.startPoint, firstSegment.endPoint, secondSegment.startPoint);
    //aca por el final
    float side2 = getSideOfLine(firstSegment.startPoint, firstSegment.endPoint, secondSegment.endPoint);
    //aca al reves
    float side3 = getSideOfLine(secondSegment.startPoint, secondSegment.endPoint, firstSegment.startPoint);
    float side4 = getSideOfLine(secondSegment.startPoint, secondSegment.endPoint, firstSegment.endPoint);

    //y aca pregunto si se cruzan realmente(si el primer punto del segundo segmento tiene distinto signo
    // que el ultimo respecto al primer segmento y viceversa)
    if ( (side1 > 0) != (side2 > 0)  &&  (side3 > 0) != (side4 > 0) )
    {
        return true;
    }
    return false;
}


bool buildQuadrilateral(Segment segments[4], Quadrilateral& resultQuadrilateral)
{
    // Guardamos todos los ordenes posibles sin contar el primer segmento (lo hacemos fijo porque arranca y termina en 0,
    // podria ser con 2 1 o 3 pero elegimos 0 por el indice)
    int possibleOrders[6][3] =
    {
        { 1, 2, 3 },{ 1, 3, 2 },{ 2, 1, 3 },
        { 2, 3, 1 },{ 3, 1, 2 },{ 3, 2, 1 }
    };
       
    //recorro las combinaciones
    for (int orderIndex = 0; orderIndex < 6; orderIndex++)
    {
        Segment orderedSegments[4];
        orderedSegments[0] = segments[0];
        orderedSegments[1] = segments[possibleOrders[orderIndex][0]];
        orderedSegments[2] = segments[possibleOrders[orderIndex][1]];
        orderedSegments[3] = segments[possibleOrders[orderIndex][2]];

        //array temporal que guarda las esquinas del cuadrado
        Vector2 corners[4];
        bool allSegmentsTouch = true;
        //
        for (int cornerIndex = 0; cornerIndex < 4; cornerIndex++)
        {
            //saco cual va a ser el sig (cuando llegue a 3 el siguiente va a ser el 0, ahi cierra)
            int nextIndex = (cornerIndex + 1) % 4;

            if (!getIntersection(orderedSegments[cornerIndex], orderedSegments[nextIndex], corners[cornerIndex]))
            {
                allSegmentsTouch = false;
                break;
            }
        }
        // si no se toco en alguno salto
        if (!allSegmentsTouch)
        {
            continue;
        }
        //Aca pasamos las 4 esquinas del array temporal al verdadero, si termina devolviendo falso no importa porque lo borramos en el main
        for (int cornerIndex = 0; cornerIndex < 4; cornerIndex++)
        {
            resultQuadrilateral.vertices[cornerIndex] = corners[cornerIndex];
        }

        //Aca hacemos los 4 lados del cuadrado
        Segment firstSide, secondSide, thirdSide, fourthSide;

        firstSide.startPoint = corners[0];
        firstSide.endPoint = corners[1];

        secondSide.startPoint = corners[1];
        secondSide.endPoint = corners[2];

        thirdSide.startPoint = corners[2];
        thirdSide.endPoint = corners[3];

        fourthSide.startPoint = corners[3];
        fourthSide.endPoint = corners[0];

        //aca pregunto si no se cruzan porque sino quedaria como un moño en vez de un cuadrilatero convexo
        if (segmentsCross(firstSide, thirdSide) || segmentsCross(secondSide, fourthSide))
        {
            continue;
        }

        //aca pregunto si el cuadrilatero no es degenerado
        if (calculateArea(resultQuadrilateral) < 1.0f)
        {
            continue;
        }

        return true;
    }
    return false;
}

float calculatePerimeter(Quadrilateral& quadrilateral)
{
    float perimeter = 0;
    for (int currentIndex = 0; currentIndex < 4; currentIndex++)
    {
       
        int nextIndex = (currentIndex + 1) % 4;
        Vector2 currentVertex = quadrilateral.vertices[currentIndex];
        Vector2 nextVertex = quadrilateral.vertices[nextIndex];
        //la distancia entre la esquina actual y la siguiente y las sumo (4 veces)
        perimeter += distanceBetween(currentVertex, nextVertex);
    }
    return perimeter;
}



bool isPointInsideQuadrilateral(Vector2 testPoint, Quadrilateral& quadrilateral)
{
    bool isInside = false;
    for (int currentIndex = 0; currentIndex < 4; currentIndex++)
    {
        // lo mismo que arriba pero ahora con la anterior no con la siguiente 
        int previousIndex = (currentIndex + 3) % 4;
        Vector2 currentVertex = quadrilateral.vertices[currentIndex];
        Vector2 previousVertex = quadrilateral.vertices[previousIndex];

        // chequeo si el punto esta entre una equina de arriba y otra de abajo 
        if ((currentVertex.y > testPoint.y) != (previousVertex.y > testPoint.y))
        {
            //la diferencia entre los dos vertices en x (si es un cuadrado perfecto da 0) por (la diferencia en y tambien) 
            // / (la diferencia en y) mas por donde arranca el vertice actual en x, nos da un punto en X 

            //https://wrfranklin.org/Research/Short_Notes/pnpoly.html
            //https://en.wikipedia.org/wiki/Point_in_polygon?utm_source
            //https://algorithms.alexli.ca/point-in-polygon/?utm_source

            float crossingX = (previousVertex.x - currentVertex.x) * (testPoint.y - currentVertex.y) /
                (previousVertex.y - currentVertex.y) + currentVertex.x;
            //comparamos si esta a la izquierda (cada vuelta lo volvemos a calcular en crossingX)
            if (testPoint.x < crossingX)
            {
                isInside = !isInside;
            }
        }
    }
    return isInside;
}

bool areOverlapping(Quadrilateral& firstQuadrilateral, Quadrilateral& secondQuadrilateral)
{
    
    for (int firstSideIndex = 0; firstSideIndex < 4; firstSideIndex++)
    {

        Segment firstSide;
        firstSide.startPoint = firstQuadrilateral.vertices[firstSideIndex];
        firstSide.endPoint = firstQuadrilateral.vertices[(firstSideIndex + 1) % 4];

        for (int secondSideIndex = 0; secondSideIndex < 4; secondSideIndex++)
        {
            Segment secondSide;
            secondSide.startPoint = secondQuadrilateral.vertices[secondSideIndex];
            secondSide.endPoint = secondQuadrilateral.vertices[(secondSideIndex + 1) % 4];

            if (segmentsCross(firstSide, secondSide))
            {
                return true;
            }
        }
    }
    //Aca es por si entra todo el cuadtrado (solo chequeamos 1 vertice)
    if (isPointInsideQuadrilateral(firstQuadrilateral.vertices[0], secondQuadrilateral))
    {
        return true;
    }
    if (isPointInsideQuadrilateral(secondQuadrilateral.vertices[0], firstQuadrilateral))
    {
        return true;
    }
    return false;
}

void moveQuadrilateral(Quadrilateral& quadrilateral, Vector2 movement)
{
    for (int vertexIndex = 0; vertexIndex < 4; vertexIndex++)
    {
        quadrilateral.vertices[vertexIndex].x += movement.x;
        quadrilateral.vertices[vertexIndex].y += movement.y;
    }
}

int main()
{
    InitWindow(1000, 700, "TP1");
    SetTargetFPS(60);

    vector<Vector2> clickedPoints;              
    vector<Segment> pendingSegments;               
    vector<Quadrilateral> quadrilaterals;
    int selectedQuadrilateralIndex = 0;

    while (!WindowShouldClose())
    {
       
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            clickedPoints.push_back(GetMousePosition());

            if (clickedPoints.size() == 2)
            {
                Segment newSegment;
                newSegment.startPoint = clickedPoints[0];
                newSegment.endPoint = clickedPoints[1];
                pendingSegments.push_back(newSegment);
                clickedPoints.clear();
            }

            if (pendingSegments.size() == 4)
            {
                Segment segmentsArray[4];
                for (int segmentIndex = 0; segmentIndex < 4; segmentIndex++) {
                    segmentsArray[segmentIndex] = pendingSegments[segmentIndex];
                }

                Quadrilateral newQuadrilateral;
                if (buildQuadrilateral(segmentsArray, newQuadrilateral))
                {
                    quadrilaterals.push_back(newQuadrilateral);
                    selectedQuadrilateralIndex = (int)quadrilaterals.size() - 1;
                }
                //si no se arma chau
                pendingSegments.clear();
            }
        }

        if (IsKeyPressed(KEY_TAB) && quadrilaterals.size() > 0)
        {
            selectedQuadrilateralIndex = (selectedQuadrilateralIndex + 1) % quadrilaterals.size();
        }

        if (quadrilaterals.size() > 0)
        {
            float movementSpeed = 3.0f;
            Vector2 movement = { 0, 0 };

            if (IsKeyDown(KEY_RIGHT))
            {
                movement.x += movementSpeed;
            }
            if (IsKeyDown(KEY_LEFT))
            {
                movement.x -= movementSpeed;
            }
            if (IsKeyDown(KEY_UP))
            {
                movement.y -= movementSpeed;
            }
            if (IsKeyDown(KEY_DOWN))
            {
                movement.y += movementSpeed;
            }

            moveQuadrilateral(quadrilaterals[selectedQuadrilateralIndex], movement);
        }


        BeginDrawing();
        ClearBackground(RAYWHITE);

        for (int quadrilateralIndex = 0; quadrilateralIndex < (int)quadrilaterals.size(); quadrilateralIndex++)
        {
            Color drawColor = BLUE;
            if (quadrilateralIndex == selectedQuadrilateralIndex)
            {
                drawColor = RED;
            }

            for (int sideIndex = 0; sideIndex < 4; sideIndex++)
            {
                DrawLineEx(quadrilaterals[quadrilateralIndex].vertices[sideIndex],
                    quadrilaterals[quadrilateralIndex].vertices[(sideIndex + 1) % 4],
                    3, drawColor);
            }
            DrawText(TextFormat("Q%d", quadrilateralIndex + 1),
                (int)quadrilaterals[quadrilateralIndex].vertices[0].x + 5,
                (int)quadrilaterals[quadrilateralIndex].vertices[0].y + 5,
                18, drawColor);
        }

        for (int segmentIndex = 0; segmentIndex < (int)pendingSegments.size(); segmentIndex++)
        {
            DrawLineEx(pendingSegments[segmentIndex].startPoint, pendingSegments[segmentIndex].endPoint, 2, DARKGREEN);
            DrawCircleV(pendingSegments[segmentIndex].startPoint, 4, DARKGREEN);
            DrawCircleV(pendingSegments[segmentIndex].endPoint, 4, DARKGREEN);
        }

        for (int pointIndex = 0; pointIndex < (int)clickedPoints.size(); pointIndex++)
        {
            DrawCircleV(clickedPoints[pointIndex], 4, ORANGE);
        }

        DrawText("Click: pone puntos (2 puntos = 1 segmento, 4 segmentos = cuadrilatero)", 10, 10, 18, BLACK);
        DrawText("TAB: cambiar el cuadrilatero | Flechitas: mover el cuadrilatero seleccionado (rojo)", 10, 32, 18, BLACK);
        DrawText(TextFormat("Segmentos pendientes: %d / 4", (int)pendingSegments.size()), 10, 54, 18, DARKGREEN);

        int textY = 90;
        for (int quadrilateralIndex = 0; quadrilateralIndex < (int)quadrilaterals.size(); quadrilateralIndex++)
        {
            DrawText(TextFormat("Q%d -> Area: %.2f  Perimetro: %.2f", quadrilateralIndex + 1,
                calculateArea(quadrilaterals[quadrilateralIndex]),
                calculatePerimeter(quadrilaterals[quadrilateralIndex])),
                10, textY, 18, DARKGRAY);
            textY += 22;
        }


        textY += 10;
        for (int firstIndex = 0; firstIndex < (int)quadrilaterals.size(); firstIndex++)
        {
            for (int secondIndex = firstIndex + 1; secondIndex < (int)quadrilaterals.size(); secondIndex++)
            {
                if (areOverlapping(quadrilaterals[firstIndex], quadrilaterals[secondIndex]))
                {
                    DrawText(TextFormat("Q%d Y Q%d se estan solapando", firstIndex + 1, secondIndex + 1),
                        10, textY, 18, MAROON);
                    textY += 22;
                }
            }
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}