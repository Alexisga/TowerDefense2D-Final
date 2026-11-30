// Declara la ruta fija y las casillas de construcción del escenario.
#pragma once
#include "GameTypes.h"
#include <vector>
class AssetManager;
class GameMap
{
  public:
    GameMap();
    const std::vector<Vector2> &Waypoints() const
    {
        return waypoints_;
    }
    const std::vector<Vector2> &BuildSlots() const
    {
        return slots_;
    }
    // Devuelve el índice de la casilla que contiene position, o -1 fuera de ellas.
    int SlotAt(Vector2 position) const;
    // Comprueba únicamente la zona; Game verifica la ocupación y las monedas.
    bool IsPermitted(Vector2 position) const;
    // Comprueba si un tramo de la ruta pasa dentro del alcance.
    bool RouteInRange(Vector2 position, float range) const;
    // Representa el escenario sin cambiar la ruta que utilizan los enemigos.
    void Draw(const AssetManager &assets) const;

  private:
    std::vector<Vector2> waypoints_, slots_;
};
