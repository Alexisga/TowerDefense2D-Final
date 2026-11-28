// Declara una torre que selecciona objetivos y genera proyectiles según su tipo.
#pragma once
#include "Projectile.h"
class AssetManager;
class Tower
{
  public:
    // Asocia el tipo de torre con su posición y la casilla ocupada.
    Tower(TowerType type, Vector2 position, int slot);
    // Descuenta dt en segundos de la espera y añade un disparo cuando hay un objetivo.
    void Update(float dt, const std::vector<Enemy> &enemies, std::vector<Projectile> &shots);
    // Devuelve el identificador del enemigo activo más cercano en alcance, o -1.
    int FindTarget(const std::vector<Enemy> &enemies) const;
    void Draw(const AssetManager &assets) const;
    int Slot() const
    {
        return slot_;
    }
    TowerType Type() const
    {
        return type_;
    }
    Vector2 Position() const
    {
        return position_;
    }
    float Cooldown() const
    {
        return cooldown_;
    }

  private:
    TowerType type_;
    Vector2 position_;
    int slot_;
    float cooldown_ = 0;
};
