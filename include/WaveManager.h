// Declara la progresión de oleadas y los tiempos de aparición de enemigos.
#pragma once
#include "Enemy.h"
class WaveManager
{
  public:
    explicit WaveManager(GameConfig config = {});
    // Restablece la progresión y la espera inicial para una nueva partida.
    void Reset();
    // Añade enemigos en spawn y devuelve true cuando comienza una nueva oleada.
    // Recibe dt en segundos y fieldEmpty para coordinar la espera entre oleadas.
    bool Update(float dt, bool fieldEmpty, std::vector<Enemy> &enemies, Vector2 spawn);
    // Exige terminar todas las apariciones y que no queden enemigos en el campo.
    bool Finished(bool fieldEmpty) const;
    int Current() const
    {
        return current_;
    }
    // Calculan cantidad, vida y velocidad a partir del número de oleada.
    int CountFor(int wave) const;
    int LifeFor(int wave) const;
    float SpeedFor(int wave) const;
    // Enemigos que aún faltan por aparecer en la oleada actual.
    int Remaining() const
    {
        return remaining_;
    }
    float Timer() const
    {
        return timer_;
    }

  private:
    GameConfig config_;
    int current_ = 0, remaining_ = 0, nextId_ = 1;
    float timer_ = 0;
    bool spawning_ = false;
};
