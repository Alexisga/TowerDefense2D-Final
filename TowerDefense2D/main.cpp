// Inicia Raylib y ejecuta el ciclo de entrada, actualización y dibujo del juego.

#include "Game.h"
#include <algorithm>
#include <array>

// Resuelve los recursos, abre la ventana y mantiene el juego activo hasta que se cierre.
int main()
{
    // El paquete usa assets junto al EXE. Visual Studio puede generar el EXE
    // en x64/Debug o en TowerDefense2D/x64/Debug: no asumir una profundidad fija.
    // Busca dónde se encuentran los archivos necesarios para ejecutar el juego.
    auto directory = std::filesystem::path(GetApplicationDirectory());
    for (auto candidate = directory; !candidate.empty();)
    {
        const bool besideExecutable = candidate == directory;
        const bool projectRoot = std::filesystem::exists(candidate / "TowerDefense2D.slnx");
        if ((besideExecutable || projectRoot) &&
            std::filesystem::is_directory(candidate / "assets"))
        {
            directory = std::filesystem::weakly_canonical(candidate);
            break;
        }
        const auto parent = candidate.parent_path();
        if (parent == candidate)
            break;
        candidate = parent;
    }
    // Busca audio en la carpeta de recursos o en la raiz del repositorio.
    std::filesystem::path audioDir = directory / "audio";
    for (auto candidate = directory; !candidate.empty();)
    {
        if (std::filesystem::is_directory(candidate / "audio"))
        {
            audioDir = candidate / "audio";
            break;
        }
        if (std::filesystem::is_directory(candidate / "assets" / "audio"))
        {
            audioDir = candidate / "assets" / "audio";
            break;
        }
        const auto parent = candidate.parent_path();
        if (parent == candidate)
            break;
        candidate = parent;
    }
    std::filesystem::current_path(directory);
    TraceLog(LOG_INFO, "PATH: Recursos y datos: %s", directory.string().c_str());
    // Configura Raylib antes de crear la ventana y de cargar recursos gráficos.
    SetConfigFlags(FLAG_MSAA_4X_HINT); // Solicita suavizado de bordes gráficos mediante MSAA 4x.
    InitWindow(1280, 720, "Tower Defense 2D");

    SetExitKey(KEY_NULL); // Esc cancela la construcción; la X cierra la ventana.
    SetTargetFPS(60);
    InitAudioDevice();
    const bool audioReady = IsAudioDeviceReady();
    Music music{};
    Sound shot{}, horn{}, hit{}, build{}, baseDamage{};
    std::array<Sound, 2> footsteps{};
    float intensity = 0.0f;
    float timeToFootstep = 0.0f;
    size_t nextFootstep = 0;
    bool muted = false;
    if (audioReady)
    {
        const auto loadEffect = [](const std::filesystem::path &path, float volume)
        {
            Sound sound{};
            if (std::filesystem::is_regular_file(path))
            {
                sound = LoadSound(path.string().c_str());
                if (sound.frameCount > 0)
                    SetSoundVolume(sound, volume);
            }
            return sound;
        };
        const auto musicPath = audioDir / "Loop_The_Bards_Tale.wav";
        if (std::filesystem::is_regular_file(musicPath))
        {
            music = LoadMusicStream(musicPath.string().c_str());
            if (music.frameCount > 0)
            {
                music.looping = true;
                SetMusicVolume(music, 0.23f);
                PlayMusicStream(music);
            }
        }
        const auto kenney = audioDir / "kenney_impact-sounds" / "Audio";
        shot = loadEffect(audioDir / "sfxmint-impact-bow-20.wav", 0.45f);
        horn = loadEffect(audioDir / "sfxmint-war-horn-04.wav", 0.55f);
        hit = loadEffect(kenney / "impactGeneric_light_000.ogg", 0.35f);
        build = loadEffect(kenney / "impactPlank_medium_000.ogg", 0.45f);
        baseDamage = loadEffect(kenney / "impactWood_heavy_000.ogg", 0.50f);
        footsteps[0] = loadEffect(kenney / "footstep_grass_000.ogg", 0.16f);
        footsteps[1] = loadEffect(kenney / "footstep_grass_001.ogg", 0.16f);
    }
    else
        TraceLog(LOG_WARNING, "AUDIO: Dispositivo no disponible; juego sin sonido.");

    const auto playEffect = [](Sound sound)
    {
        if (sound.frameCount > 0)
            PlaySound(sound);
    };

    {
        // Este ámbito destruye Game y sus recursos antes del cierre del contexto gráfico.
        Game game; // Objeto
        game.LoadAssets(); // Llama a un método del objeto para cargar los recursos gráficos
        // Cada cuadro procesa la entrada, avanza la simulación y dibuja el resultado.
        while (!WindowShouldClose())
        {
            const auto beforeShots = game.AudioShots();
            const auto beforeHits = game.AudioHits();
            const auto beforeWaves = game.AudioWaves();
            const auto beforeTowers = game.Towers().size();
            const int beforeLife = game.Life();
            const float dt = std::min(GetFrameTime(), 0.1f);
            game.HandleInput();
            game.Update(dt);
            if (audioReady && IsKeyPressed(KEY_M))
            {
                muted = !muted;
                SetMasterVolume(muted ? 0.0f : 1.0f);
            }

            const bool paused = game.State() == GameState::PAUSADA;
            const bool enemiesMoving = game.State() == GameState::ACTIVA && !game.Enemies().empty();
            if (music.frameCount > 0)
            {
                if (paused)
                {
                    if (IsMusicStreamPlaying(music))
                        PauseMusicStream(music);
                }
                else
                {
                    if (!IsMusicStreamPlaying(music))
                        ResumeMusicStream(music);
                    const float target = enemiesMoving ? 1.0f : 0.0f;
                    intensity += (target - intensity) * std::min(dt * 2.0f, 1.0f);
                    SetMusicVolume(music, 0.23f + 0.07f * intensity);
                    UpdateMusicStream(music);
                }
            }

            if (shot.frameCount > 0 && game.AudioShots() != beforeShots)
            {
                SetSoundPitch(shot, GetRandomValue(92, 108) / 100.0f);
                playEffect(shot);
            }
            if (game.AudioHits() != beforeHits)
                playEffect(hit);
            if (game.AudioWaves() != beforeWaves)
                playEffect(horn);
            if (game.Towers().size() > beforeTowers)
                playEffect(build);
            if (game.Life() < beforeLife)
                playEffect(baseDamage);

            // Una pisada por intervalo para el grupo, aunque coincidan muchos enemigos.
            if (enemiesMoving)
            {
                timeToFootstep -= dt;
                if (timeToFootstep <= 0.0f)
                {
                    playEffect(footsteps[nextFootstep]);
                    nextFootstep = (nextFootstep + 1) % footsteps.size();
                    timeToFootstep = 0.50f;
                }
            }
            else
            {
                if (timeToFootstep > 0.0f)
                    for (Sound step : footsteps)
                        if (step.frameCount > 0)
                            StopSound(step);
                timeToFootstep = 0.0f;
            }

            BeginDrawing(); // Dibuja el estado actual del videojuego entre BeginDrawing() y EndDrawing().
            game.Draw(); 
            EndDrawing();
            if (IsKeyPressed(KEY_F12))
            {
                std::filesystem::create_directories("data");
                TakeScreenshot("data/captura.png");
            }
        }
    }

    // Cierra Raylib después de liberar los recursos de Game.
    if (music.frameCount > 0)
        UnloadMusicStream(music);
    for (Sound sound : {shot, horn, hit, build, baseDamage, footsteps[0], footsteps[1]})
        if (sound.frameCount > 0)
            UnloadSound(sound);
    if (audioReady)
        CloseAudioDevice();
    CloseWindow();

    return 0;
}
