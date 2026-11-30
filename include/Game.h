// Declara el coordinador de la partida y los sistemas que mantiene conectados.
#pragma once
#include "AssetManager.h"
#include "CsvLogger.h"
#include "GameMap.h"
#include "GameUI.h"
#include "Tower.h"
#include "WaveManager.h"
#include <filesystem>
class Game
{
  public:
    // Recibe los parámetros de la partida y la ruta del registro CSV.
    explicit Game(GameConfig config = {}, std::filesystem::path log = "data/eventos.csv");
    // Se utiliza después de abrir la ventana, cuando Raylib puede cargar texturas.
    void LoadAssets()
    {
        assets_.Load();
    }
    // Traduce teclado y ratón en acciones permitidas por el estado actual.
    void HandleInput();
    // La versión sin parámetros toma el tiempo de Raylib; dt se expresa en segundos.
    void Update();
    void Update(float dt);
    // La versión con pointer permite dibujar la previsualización en una posición indicada.
    void Draw();
    void Draw(Vector2 pointer);
    // Inicia desde el menú o un resultado final y restablece los datos de la partida.
    void Start();
    // Devuelve si se pudo seleccionar el tipo de torre durante una partida activa.
    bool SelectTower(TowerType type);
    // Devuelve true solo si valida la casilla, construye la torre y descuenta su coste.
    bool TryBuild(Vector2 position);
    // Alterna entre partida activa y pausa, conservando las entidades y temporizadores.
    void TogglePause();
    // Inicia otra partida únicamente desde victoria o derrota.
    void Restart();
    // Consultas de solo lectura del estado y los sistemas de la partida.
    GameState State() const
    {
        return state_;
    }
    unsigned long long AudioShots() const { return audioShots_; }
    unsigned long long AudioHits() const { return audioHits_; }
    unsigned long long AudioWaves() const { return audioWaves_; }
    int Coins() const
    {
        return coins_;
    }
    int Life() const
    {
        return life_;
    }
    int Kills() const
    {
        return kills_;
    }
    float ActiveTime() const
    {
        return activeTime_;
    }
    const std::vector<Enemy> &Enemies() const
    {
        return enemies_;
    }
    const std::vector<Tower> &Towers() const
    {
        return towers_;
    }
    const std::vector<Projectile> &Projectiles() const
    {
        return shots_;
    }
    const WaveManager &Waves() const
    {
        return waves_;
    }
    const GameMap &Map() const
    {
        return map_;
    }
    const std::string &MatchId() const
    {
        return matchId_;
    }
    const std::string &LoggerError() const
    {
        return logger_.Error();
    }

  private:
    void Log(const std::string &event, const std::string &detail = "", // registra un acontecimiento.
             const std::string &result = "");
    bool Occupied(int slot) const; // comprueba si una casilla está ocupada.
    const char *RangeError(int slot) const;
    void Finish(GameState result);// establece el resultado final de una partida.
    GameConfig config_;
    GameState state_ = GameState::MENU;
    GameMap map_;
    WaveManager waves_;
    AssetManager assets_;
    GameUI ui_;
    CsvLogger logger_;
    std::vector<Enemy> enemies_; // Coleccion: Contiene todos los enemigos presentes en la partida
    std::vector<Tower> towers_; // Coleccion: Contiene las torres construidas
    std::vector<Projectile> shots_; 
    // Aqui se almacenan datos como monedas, vida, enemigos eliminados, tiempo transcurrido, selección de torre y errores de interfaz.
    unsigned long long audioShots_ = 0, audioHits_ = 0, audioWaves_ = 0;
    int coins_, life_, kills_ = 0;
    float activeTime_ = 0, messageTime_ = 0;
    bool selected_ = false, error_ = false;
    TowerType selection_ = TowerType::Basic;
    std::string matchId_, message_ = "Selecciona una torre y una casilla libre.";
};
