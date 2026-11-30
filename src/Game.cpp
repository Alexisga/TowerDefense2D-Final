// Coordina los estados, el combate, la economía y el registro de la partida.
#include "Game.h"
#include <algorithm>
#include <cmath>
Game::Game(GameConfig c, std::filesystem::path log)
    : config_(c), waves_(c), logger_(std::move(log)), coins_(c.initialCoins), life_(c.baseLife)
{
}
// Reúne el estado actual y lo entrega al registro de eventos.
void Game::Log(const std::string &event, const std::string &detail, const std::string &result)
{
    logger_.Write(
        {matchId_, activeTime_, event, waves_.Current(), life_, coins_, kills_, result, detail});
}
// Vacía las entidades y restablece economía, vida, tiempos e identidad de la partida.
void Game::Start()
{
    if (state_ != GameState::MENU && state_ != GameState::VICTORIA && state_ != GameState::DERROTA)
        return;
    enemies_.clear();
    towers_.clear();
    shots_.clear();
    waves_.Reset();
    coins_ = config_.initialCoins;
    life_ = config_.baseLife;
    kills_ = 0;
    activeTime_ = 0;
    selected_ = false;
    error_ = false;
    messageTime_ = 0;
    state_ = GameState::ACTIVA;
    message_ = "Selecciona una torre y una casilla libre.";
    matchId_ = CsvLogger::NewMatchId();
    Log("INICIO_PARTIDA");
}
// Conserva el tipo elegido para que una construcción posterior utilice sus atributos.
bool Game::SelectTower(TowerType t)
{
    if (state_ != GameState::ACTIVA)
        return false;
    selection_ = t;
    selected_ = true;
    error_ = false;
    messageTime_ = 0;
    return true;
}
// Consulta las torres existentes por índice de casilla.
bool Game::Occupied(int slot) const
{
    return std::any_of(towers_.begin(), towers_.end(),
                       [slot](const Tower &t) { return t.Slot() == slot; });
}
// Usa el centro donde quedaría la torre, igual que la lógica de disparo.
const char *Game::RangeError(int slot) const
{
    const Vector2 center = map_.BuildSlots()[slot];
    if (map_.RouteInRange(center, Stats(selection_).range))
        return nullptr;
    if (selection_ == TowerType::Basic && map_.RouteInRange(center, Stats(TowerType::LongRange).range))
        return "Solo torre de largo alcance.";
    return "La ruta está fuera del alcance de esta torre.";
}
// Valida la construcción antes de cambiar las torres o las monedas; informa si se realizó.
bool Game::TryBuild(Vector2 p)
{
    if (state_ != GameState::ACTIVA || !selected_)
        return false;
    // Rechaza zonas no permitidas y casillas ocupadas antes de comprobar el saldo.
    int slot = map_.SlotAt(p);
    error_ = true;
    messageTime_ = 2;
    if (slot < 0)
    {
        message_ = "No puedes construir en esta zona.";
        return false;
    }
    if (Occupied(slot))
    {
        message_ = "Esta casilla ya está ocupada.";
        return false;
    }
    if (const char *rangeError = RangeError(slot))
    {
        message_ = rangeError;
        return false;
    }
    // El coste depende del tipo seleccionado; un saldo insuficiente no modifica monedas ni torres.
    auto stats = Stats(selection_);
    if (coins_ < stats.cost)
    {
        message_ = "Monedas insuficientes para construir esta torre.";
        return false;
    }
    // Validaciones completas antes de modificar el saldo o las entidades.
    towers_.emplace_back(selection_, map_.BuildSlots()[slot], slot);
    coins_ -= stats.cost;
    error_ = false;
    message_ = "Torre construida: -" + std::to_string(stats.cost) + " monedas.";
    Log("TORRE_CONSTRUIDA", std::string(selection_ == TowerType::Basic ? "Basic" : "LongRange") +
                                "; casilla=" + std::to_string(slot));
    return true;
}
// Registra cada transición entre partida activa y pausa.
void Game::TogglePause()
{
    if (state_ == GameState::ACTIVA)
    {
        state_ = GameState::PAUSADA;
        Log("PAUSA");
    }
    else if (state_ == GameState::PAUSADA)
    {
        state_ = GameState::ACTIVA;
        Log("REANUDACION");
    }
}
// Reutiliza la inicialización completa cuando la partida ya tiene un resultado.
void Game::Restart()
{
    if (state_ == GameState::VICTORIA || state_ == GameState::DERROTA)
        Start();
}
// Procesa las acciones de cada pantalla y evita construir desde el menú o la pausa.
void Game::HandleInput()
{
    const Vector2 mouse = GetMousePosition();
    bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (state_ == GameState::MENU)
    {
        if ((click && CheckCollisionPointRec(mouse, GameUI::ActionButton())) ||
            IsKeyPressed(KEY_ENTER))
            Start();
        return;
    }
    if (state_ == GameState::VICTORIA || state_ == GameState::DERROTA)
    {
        if ((click && CheckCollisionPointRec(mouse, GameUI::ActionButton())) ||
            IsKeyPressed(KEY_ENTER))
            Restart();
        return;
    }
    if (IsKeyPressed(KEY_P) || (click && CheckCollisionPointRec(mouse, GameUI::PauseButton())))
    {
        TogglePause();
        return;
    }
    if (state_ == GameState::PAUSADA)
    {
        if ((click && CheckCollisionPointRec(mouse, GameUI::ActionButton())) ||
            IsKeyPressed(KEY_ENTER))
            TogglePause();
        return;
    }
    // Durante la partida, permite cancelar la selección o elegir otro tipo de torre.
    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    {
        selected_ = false;
        messageTime_ = 0;
    }
    if (IsKeyPressed(KEY_ONE))
        SelectTower(TowerType::Basic);
    if (IsKeyPressed(KEY_TWO))
        SelectTower(TowerType::LongRange);
    if (click)
    {
        if (CheckCollisionPointRec(mouse, GameUI::BasicButton()))
            SelectTower(TowerType::Basic);
        else if (CheckCollisionPointRec(mouse, GameUI::LongButton()))
            SelectTower(TowerType::LongRange);
        else if (CheckCollisionPointRec(mouse, {24, 112, 888, 536}))
            TryBuild(mouse);
    }
}
// Adapta el tiempo del cuadro de Raylib a la actualización de la simulación.
void Game::Update()
{
    Update(GetFrameTime());
}
// Coordina una actualización con tiempo válido; la pausa y los resultados congelan la simulación.
void Game::Update(float dt)
{
    if (state_ != GameState::ACTIVA || !std::isfinite(dt) || dt <= 0)
        return;
    activeTime_ += dt;
    messageTime_ = std::max(0.0f, messageTime_ - dt);
    // Genera apariciones y actualiza movimiento, disparos e impactos, en ese orden.
    if (waves_.Update(dt, enemies_.empty(), enemies_, map_.Waypoints().front()))
    {
        ++audioWaves_;
        Log("INICIO_OLEADA");
    }
    for (auto &e : enemies_)
        e.Update(dt, map_.Waypoints());
    const auto previousShots = shots_.size();
    for (auto &t : towers_)
        t.Update(dt, enemies_, shots_);
    audioShots_ += shots_.size() - previousShots;
    for (auto &s : shots_)
    {
        s.Update(dt, enemies_);
        if (s.Hit())
            ++audioHits_;
    }
    // Liquida cada enemigo inactivo una vez antes de retirarlo:
    // la eliminación entrega monedas y el escape descuenta vida de la base.
    for (const auto &e : enemies_)
    {
        if (e.State() == EnemyState::Killed)
        {
            ++kills_;
            coins_ += e.Reward();
            Log("ENEMIGO_ELIMINADO", "enemigo=" + std::to_string(e.Id()));
        }
        else if (e.State() == EnemyState::Escaped)
        {
            life_ = std::max(0, life_ - e.BaseDamage());
            Log("BASE_DAÑADA", "enemigo=" + std::to_string(e.Id()));
        }
    }
    // Retira entidades resueltas para evitar repetir recompensas, daño o impactos.
    std::erase_if(enemies_, [](const Enemy &e) { return !e.Active(); });
    std::erase_if(shots_, [](const Projectile &s) { return !s.Active(); });
    // La derrota tiene prioridad; la victoria requiere completar las oleadas y vaciar el campo.
    if (life_ == 0)
        Finish(GameState::DERROTA);
    else if (waves_.Finished(enemies_.empty()))
        Finish(GameState::VICTORIA);
}
// Guarda el resultado, cancela la selección y registra el cierre de la partida.
void Game::Finish(GameState s)
{
    state_ = s;
    selected_ = false;
    error_ = s == GameState::DERROTA;
    message_ = error_ ? "La fortaleza ha caído." : "¡Todas las oleadas han sido superadas!";
    Log("PARTIDA_FINALIZADA", "", error_ ? "DERROTA" : "VICTORIA");
}
// Usa la posición del ratón para representar la selección actual.
void Game::Draw()
{
    Draw(GetMousePosition());
}
// Dibuja el escenario y prepara los datos que la interfaz necesita mostrar.
void Game::Draw(Vector2 pointer)
{
    ClearBackground(Color{23, 32, 23, 255});
    map_.Draw(assets_);
    for (const auto &t : towers_)
        t.Draw(assets_);
    for (const auto &e : enemies_)
        e.Draw(assets_, activeTime_);
    for (const auto &s : shots_)
        s.Draw();
    std::string message = message_;
    bool error = error_;
    // Previsualiza alcance y validez sin construir ni descontar monedas.
    // La construcción efectiva y el cobro se realizan en TryBuild.
    if (state_ == GameState::ACTIVA && messageTime_ <= 0)
    {
        error = false;
        message = "Selecciona una torre y una casilla libre.";
    }
    if (state_ == GameState::ACTIVA && selected_)
    {
        if (CheckCollisionPointRec(pointer, {24, 112, 888, 536}))
        {
            const int slot = map_.SlotAt(pointer);
            const bool occupied = slot >= 0 && Occupied(slot);
            const char *rangeError = slot >= 0 && !occupied ? RangeError(slot) : nullptr;
            if (messageTime_ <= 0 || rangeError)
            {
                const auto stats = Stats(selection_);
                const bool valid = slot >= 0 && !occupied && !rangeError && coins_ >= stats.cost;
                const Vector2 center = slot >= 0 ? map_.BuildSlots()[slot] : pointer;
                const Color c = valid ? Color{134, 205, 122, 255} : Color{230, 89, 68, 255};
                BeginScissorMode(25, 113, 886, 534);
                DrawCircleV(center, stats.range, Fade(c, 0.1f));
                DrawCircleLinesV(center, stats.range, Fade(c, 0.6f));
                DrawRectangleLinesEx({center.x - 22, center.y - 22, 44, 44}, 2, c);
                if (valid)
                    assets_.Sprite(selection_ == TowerType::Basic ? "basic" : "long", center, 1,
                                   Fade(WHITE, 0.55f));
                else
                {
                    assets_.Texture("icon-invalid", {center.x - 12, center.y - 12, 24, 24});
                    assets_.Texture("icon-warning", {center.x + 9, center.y - 34, 21, 21});
                }
                EndScissorMode();
                error = !valid;
                if (rangeError)
                    message = rangeError;
                else if (valid)
                    message = "Casilla válida. Clic para construir: " + std::to_string(stats.cost) +
                              " monedas.";
                else if (slot < 0)
                    message = "No puedes construir en esta zona.";
                else if (occupied)
                    message = "Esta casilla ya está ocupada.";
                else
                    message = "Monedas insuficientes.";
            }
        }
        else if (messageTime_ <= 0)
            message = "Torre seleccionada. Elige una casilla marcada.";
    }
    // Comunica los errores del CSV en la barra de mensajes.
    if (!logger_.Error().empty())
    {
        message = "Registro CSV: " + logger_.Error();
        error = true;
    }
    if (state_ == GameState::PAUSADA)
    {
        message = "La partida está en pausa.";
        error = false;
    }
    // Muestra la espera entre oleadas únicamente cuando no quedan enemigos ni apariciones.
    float next = enemies_.empty() && waves_.Remaining() == 0 ? waves_.Timer() : 0;
    ui_.Draw(assets_,
             {state_, life_, config_.baseLife, coins_, waves_.Current(), config_.totalWaves, kills_,
              selected_, selection_, message, error, next, activeTime_});
}
