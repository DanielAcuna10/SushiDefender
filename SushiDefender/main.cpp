#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <algorithm>
#include "Player.h"
#include "Knife.h"
#include "Enemy.h"

// Constantes del juego
const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const float FPS = 60.0;

// Constantes de dificultad
const float INITIAL_SPAWN_DELAY = 5.0f;      // Segundos entre spawns al inicio
const float MIN_SPAWN_DELAY = 0.3f;          // Delay mínimo (máxima dificultad)
const float DIFFICULTY_INCREASE_RATE = 0.01f; // Qué tan rápido aumenta la dificultad

// Constantes de juego
const int INITIAL_LIVES = 3;                 // Vidas iniciales del jugador
const int MAX_RANKINGS = 10;                 // Máximo de puntuaciones a guardar

// Estados del juego
enum GameState {
    MENU,
    PLAYING,
    GAME_OVER,
    ENTER_NAME,
    RANKING
};

// Estructura para almacenar puntuaciones
struct ScoreEntry {
    std::string name;
    int score;
    
    // Constructor
    ScoreEntry(std::string n = "", int s = 0) : name(n), score(s) {}
};

// Estructura para botones
struct Button {
    float x, y, width, height;
    const char* text;
    bool hovered;
};

// Función para verificar si el mouse está sobre un botón
bool isMouseOverButton(Button btn, float mouse_x, float mouse_y) {
    return (mouse_x >= btn.x && mouse_x <= btn.x + btn.width &&
            mouse_y >= btn.y && mouse_y <= btn.y + btn.height);
}

// Función para detectar colisión entre dos rectángulos (AABB)
bool checkCollision(float x1, float y1, float w1, float h1,
                    float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 &&
            x1 + w1 > x2 &&
            y1 < y2 + h2 &&
            y1 + h1 > y2);
}

// Función para comparar puntuaciones (para ordenar de mayor a menor)
bool compareScores(const ScoreEntry& a, const ScoreEntry& b) {
    return a.score > b.score;
}

// Función para cargar puntuaciones desde archivo
std::vector<ScoreEntry> loadScores() {
    std::vector<ScoreEntry> scores;
    std::ifstream file("rankings.txt");
    
    if (file.is_open()) {
        std::string name;
        int score;
        while (file >> score && std::getline(file >> std::ws, name)) {
            scores.push_back(ScoreEntry(name, score));
        }
        file.close();
    }
    
    return scores;
}

// Función para guardar puntuaciones en archivo
void saveScores(const std::vector<ScoreEntry>& scores) {
    std::ofstream file("rankings.txt");
    
    if (file.is_open()) {
        for (const auto& entry : scores) {
            file << entry.score << " " << entry.name << std::endl;
        }
        file.close();
    }
}

// Función para agregar una nueva puntuación
void addScore(std::vector<ScoreEntry>& scores, const std::string& name, int score) {
    scores.push_back(ScoreEntry(name, score));
    std::sort(scores.begin(), scores.end(), compareScores);
    
    // Mantener solo las mejores puntuaciones
    if (scores.size() > MAX_RANKINGS) {
        scores.resize(MAX_RANKINGS);
    }
    
    saveScores(scores);
}

// Función para dibujar un botón
void drawButton(Button btn, ALLEGRO_FONT* font) {
    // Color del botón según si está hover o no
    ALLEGRO_COLOR btn_color = btn.hovered ? 
        al_map_rgb(255, 200, 100) : al_map_rgb(220, 160, 80);
    ALLEGRO_COLOR border_color = al_map_rgb(180, 100, 50);
    ALLEGRO_COLOR text_color = al_map_rgb(50, 30, 20);

    // Dibujar fondo del botón
    al_draw_filled_rounded_rectangle(btn.x, btn.y, btn.x + btn.width, btn.y + btn.height, 
        10, 10, btn_color);
    
    // Dibujar borde
    al_draw_rounded_rectangle(btn.x, btn.y, btn.x + btn.width, btn.y + btn.height, 
        10, 10, border_color, 3);
    
    // Dibujar texto centrado
    al_draw_text(font, text_color, btn.x + btn.width / 2, btn.y + btn.height / 2 - 6,
        ALLEGRO_ALIGN_CENTER, btn.text);
}

int main() {
    // ==================== INICIALIZACIÓN DE ALLEGRO ====================
    
    // Inicializar Allegro
    if (!al_init()) {
        return -1;
    }

    // Inicializar mouse
    if (!al_install_mouse()) {
        return -1;
    }

    // Inicializar teclado
    if (!al_install_keyboard()) {
        return -1;
    }

    // Inicializar addons de Allegro
    if (!al_init_font_addon()) {
        return -1;
    }

    if (!al_init_ttf_addon()) {
        return -1;
    }

    if (!al_init_primitives_addon()) {
        return -1;
    }

    if (!al_init_image_addon()) {
        return -1;
    }

    // Crear ventana del juego
    ALLEGRO_DISPLAY* display = al_create_display(SCREEN_WIDTH, SCREEN_HEIGHT);
    if (!display) {
        return -1;
    }

    // Establecer título de la ventana
    al_set_window_title(display, "Sushi Defender");

    // Crear timer para controlar FPS
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / FPS);
    if (!timer) {
        al_destroy_display(display);
        return -1;
    }

    // Crear cola de eventos
    ALLEGRO_EVENT_QUEUE* event_queue = al_create_event_queue();
    if (!event_queue) {
        al_destroy_timer(timer);
        al_destroy_display(display);
        return -1;
    }

    // Cargar fuente por defecto
    ALLEGRO_FONT* font_title = al_create_builtin_font();
    ALLEGRO_FONT* font_text = al_create_builtin_font();

    // Cargar imagen del menú
    ALLEGRO_BITMAP* menu_background = al_load_bitmap("assets/images/menu.jpg");
    if (!menu_background) {
        // Si no se puede cargar, creamos un color de fondo alternativo
        menu_background = nullptr;
    }

    // Cargar imagen del fondo del juego
    ALLEGRO_BITMAP* game_background = al_load_bitmap("assets/images/scenary.jpg");
    if (!game_background) {
        // Si no se puede cargar, usaremos un color de fondo alternativo
        game_background = nullptr;
    }

    // Cargar sprite del cuchillo
    ALLEGRO_BITMAP* knife_sprite = al_load_bitmap("assets/images/knife.png");
    if (!knife_sprite) {
        // Si no se puede cargar, se dibujará un rectángulo simple
        knife_sprite = nullptr;
    }

    // Cargar sprite de la rata (enemigo)
    ALLEGRO_BITMAP* rat_sprite = al_load_bitmap("assets/images/rat.png");
    if (!rat_sprite) {
        // Si no se puede cargar, se dibujará una forma simple
        rat_sprite = nullptr;
    }

    // Cargar imagen de Game Over
    ALLEGRO_BITMAP* gameover_background = al_load_bitmap("assets/images/gameover.jpg");
    if (!gameover_background) {
        // Si no se puede cargar, usaremos un fondo simple
        gameover_background = nullptr;
    }

    // Cargar imagen de Ranking
    ALLEGRO_BITMAP* ranking_background = al_load_bitmap("assets/images/ranking.png");
    if (!ranking_background) {
        // Si no se puede cargar, usaremos un fondo simple
        ranking_background = nullptr;
    }

    // Cargar imagen de formulario de entrada de nombre
    ALLEGRO_BITMAP* form_background = al_load_bitmap("assets/images/form.png");
    if (!form_background) {
        // Si no se puede cargar, usaremos un fondo simple
        form_background = nullptr;
    }

    // Registrar fuentes de eventos
    al_register_event_source(event_queue, al_get_display_event_source(display));
    al_register_event_source(event_queue, al_get_timer_event_source(timer));
    al_register_event_source(event_queue, al_get_mouse_event_source());
    al_register_event_source(event_queue, al_get_keyboard_event_source());

    // Iniciar el timer
    al_start_timer(timer);

    // ==================== VARIABLES DEL JUEGO ====================
    bool running = true;
    bool redraw = true;
    GameState currentState = MENU;
    
    // Variables del mouse
    float mouse_x = 0, mouse_y = 0;
    
    // Crear botones del menú
    Button startButton = {
        SCREEN_WIDTH / 2 - 100,  // x
        360,                      // y
        200,                      // width
        50,                       // height
        "START GAME",            // text
        false                     // hovered
    };
    
    Button rankingButton = {
        SCREEN_WIDTH / 2 - 100,  // x
        420,                      // y
        200,                      // width
        50,                       // height
        "RANKING",               // text
        false                     // hovered
    };
    
    Button quitButton = {
        SCREEN_WIDTH / 2 - 100,  // x
        480,                      // y
        200,                      // width
        50,                       // height
        "QUIT",                  // text
        false                     // hovered
    };
    
    // Crear jugador (chef) - posicionado en la parte inferior central
    Player* player = new Player(
        SCREEN_WIDTH / 2 - 50,   // x (posición temporal)
        SCREEN_HEIGHT - 200,     // y (parte inferior) ← CAMBIA ESTE NÚMERO para subir/bajar al chef
        SCREEN_WIDTH,            // ancho de pantalla
        SCREEN_HEIGHT            // alto de pantalla
    );
    
    // Configurar escala del jugador ANTES de cargar el sprite
    // Valores recomendados: 0.3 (30%), 0.4 (40%), 0.5 (50%)
    // Ajusta este número para hacer al jugador más grande o pequeño
    player->SetScale(0.35f);  // 35% del tamaño original ← CAMBIA ESTE NÚMERO para el tamaño
    
    // Cargar sprite del jugador
    player->LoadSprite("assets/images/player.png");

    // Vector para almacenar los cuchillos disparados
    std::vector<Knife*> knives;

    // Vector para almacenar los enemigos
    std::vector<Enemy*> enemies;

    // Sistema de spawn de enemigos
    srand(time(NULL));  // Inicializar generador de números aleatorios
    float spawn_timer = 0.0f;           // Temporizador para spawn de enemigos
    float spawn_delay = INITIAL_SPAWN_DELAY; // Segundos entre spawns (usa la constante)
    float game_time = 0.0f;             // Tiempo total de juego
    
    // Sistema de puntuación y vidas
    int score = 0;                      // Puntos del jugador
    int lives = INITIAL_LIVES;          // Vidas del jugador
    
    // Sistema de ranking
    std::vector<ScoreEntry> rankings = loadScores();  // Cargar puntuaciones guardadas
    std::string playerName = "";                       // Nombre del jugador para el ranking
    const int MAX_NAME_LENGTH = 15;                    // Longitud máxima del nombre

    // ==================== BUCLE PRINCIPAL DEL JUEGO ====================
    while (running) {
        ALLEGRO_EVENT event;
        al_wait_for_event(event_queue, &event);

        // Evento: cierre de ventana
        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            running = false;
        }

        // Evento: timer (actualización del juego)
        if (event.type == ALLEGRO_EVENT_TIMER) {
            // Actualizar estado de hover de los botones
            if (currentState == MENU) {
                startButton.hovered = isMouseOverButton(startButton, mouse_x, mouse_y);
                rankingButton.hovered = isMouseOverButton(rankingButton, mouse_x, mouse_y);
                quitButton.hovered = isMouseOverButton(quitButton, mouse_x, mouse_y);
            }
            
            // Actualizar jugador si estamos jugando
            if (currentState == PLAYING) {
                player->Update();
                
                // Actualizar tiempo de juego y sistema de spawn de enemigos
                game_time += 1.0f / FPS;
                spawn_timer += 1.0f / FPS;
                
                // Aumentar dificultad con el tiempo (spawn más rápido)
                if (spawn_delay > MIN_SPAWN_DELAY) {
                    spawn_delay -= DIFFICULTY_INCREASE_RATE * (1.0f / FPS);
                    if (spawn_delay < MIN_SPAWN_DELAY) {
                        spawn_delay = MIN_SPAWN_DELAY;
                    }
                }
                
                // Generar nuevo enemigo cuando el timer alcanza el delay
                if (spawn_timer >= spawn_delay) {
                    spawn_timer = 0.0f;
                    
                    // Posición X aleatoria en la pantalla (dejando margen en los bordes)
                    float enemy_x = 50 + (rand() % (SCREEN_WIDTH - 150));
                    float enemy_y = -50;  // Empezar arriba de la pantalla
                    
                    // Crear nuevo enemigo (rata) con escala 0.15 (15% del tamaño)
                    Enemy* newEnemy = new Enemy(enemy_x, enemy_y, rat_sprite, 0.15f, SCREEN_HEIGHT);
                    enemies.push_back(newEnemy);
                }
                
                // Actualizar todos los cuchillos
                for (size_t i = 0; i < knives.size(); i++) {
                    knives[i]->Update();
                    
                    // Eliminar cuchillos que salieron de la pantalla
                    if (knives[i]->IsOffScreen()) {
                        delete knives[i];
                        knives.erase(knives.begin() + i);
                        i--;  // Ajustar índice después de eliminar
                    }
                }
                
                // Actualizar todos los enemigos
                for (size_t i = 0; i < enemies.size(); i++) {
                    enemies[i]->Update();
                    
                    // Verificar si el enemigo llegó al borde inferior (perdió una vida)
                    if (enemies[i]->IsOffScreen()) {
                        lives--;  // Restar una vida
                        
                        // Verificar si se acabaron las vidas
                        if (lives <= 0) {
                            // Guardar puntuación automáticamente
                            addScore(rankings, playerName, score);
                            currentState = GAME_OVER;  // Ir directo a Game Over
                        }
                        
                        delete enemies[i];
                        enemies.erase(enemies.begin() + i);
                        i--;  // Ajustar índice después de eliminar
                    }
                }
                
                // Detectar colisiones entre cuchillos y enemigos
                for (size_t i = 0; i < knives.size(); i++) {
                    bool knife_hit = false;
                    
                    for (size_t j = 0; j < enemies.size(); j++) {
                        // Verificar colisión entre cuchillo[i] y enemigo[j]
                        // Usar el hitbox de colisión más pequeño del enemigo
                        if (checkCollision(
                            knives[i]->GetX(), knives[i]->GetY(), 
                            knives[i]->GetWidth(), knives[i]->GetHeight(),
                            enemies[j]->GetCollisionX(), enemies[j]->GetCollisionY(),
                            enemies[j]->GetCollisionWidth(), enemies[j]->GetCollisionHeight())) {
                            
                            // ¡Colisión detectada!
                            score += 10;  // Sumar 10 puntos por cada enemigo eliminado
                            
                            // Eliminar el enemigo
                            delete enemies[j];
                            enemies.erase(enemies.begin() + j);
                            
                            // Marcar que el cuchillo debe eliminarse
                            knife_hit = true;
                            break;  // Salir del bucle de enemigos
                        }
                    }
                    
                    // Si el cuchillo golpeó a un enemigo, eliminarlo
                    if (knife_hit) {
                        delete knives[i];
                        knives.erase(knives.begin() + i);
                        i--;  // Ajustar índice después de eliminar
                    }
                }
            }
            
            redraw = true;
        }
        
        // Evento: teclado presionado
        if (event.type == ALLEGRO_EVENT_KEY_DOWN) {
            if (currentState == PLAYING) {
                // Movimiento del jugador
                if (event.keyboard.keycode == ALLEGRO_KEY_LEFT) {
                    player->MoveLeft();
                }
                if (event.keyboard.keycode == ALLEGRO_KEY_RIGHT) {
                    player->MoveRight();
                }
                // Disparar cuchillo hacia arriba
                if (event.keyboard.keycode == ALLEGRO_KEY_UP) {
                    // Crear un nuevo cuchillo en la posición del jugador
                    float knife_x = player->GetX() + (player->GetWidth() / 2) - 5;  // Centrar el cuchillo
                    float knife_y = player->GetY() - 10;  // Disparar desde la parte superior del jugador
                    Knife* newKnife = new Knife(knife_x, knife_y, knife_sprite, 0.15f);  // Escala pequeña (15%)
                    knives.push_back(newKnife);
                }
            }
            
            // Control en pantalla de entrada de nombre
            if (currentState == ENTER_NAME) {
                // Capturar entrada de texto (letras y espacios)
                if (event.keyboard.keycode >= ALLEGRO_KEY_A && event.keyboard.keycode <= ALLEGRO_KEY_Z) {
                    if (playerName.length() < MAX_NAME_LENGTH) {
                        char c = 'A' + (event.keyboard.keycode - ALLEGRO_KEY_A);
                        playerName += c;
                    }
                }
                // Espacio
                else if (event.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                    if (playerName.length() < MAX_NAME_LENGTH && !playerName.empty()) {
                        playerName += ' ';
                    }
                }
                // Backspace
                else if (event.keyboard.keycode == ALLEGRO_KEY_BACKSPACE) {
                    if (!playerName.empty()) {
                        playerName.pop_back();
                    }
                }
                // Enter: comenzar a jugar
                else if (event.keyboard.keycode == ALLEGRO_KEY_ENTER) {
                    if (!playerName.empty()) {
                        // Iniciar el juego
                        currentState = PLAYING;
                        
                        // Resetear variables del juego
                        spawn_timer = 0.0f;
                        spawn_delay = INITIAL_SPAWN_DELAY;
                        game_time = 0.0f;
                        score = 0;
                        lives = INITIAL_LIVES;
                        
                        // Limpiar enemigos y cuchillos
                        for (Enemy* enemy : enemies) {
                            delete enemy;
                        }
                        enemies.clear();
                        
                        for (Knife* knife : knives) {
                            delete knife;
                        }
                        knives.clear();
                    }
                }
            }
            
            // Control en pantalla de Game Over
            if (currentState == GAME_OVER) {
                // Presionar ENTER para volver al menú
                if (event.keyboard.keycode == ALLEGRO_KEY_ENTER) {
                    currentState = MENU;
                    
                    // Limpiar enemigos del juego anterior
                    for (Enemy* enemy : enemies) {
                        delete enemy;
                    }
                    enemies.clear();
                    
                    // Limpiar cuchillos del juego anterior
                    for (Knife* knife : knives) {
                        delete knife;
                    }
                    knives.clear();
                }
            }
            
            // Control en pantalla de Ranking
            if (currentState == RANKING) {
                // Presionar ESC o ENTER para volver al menú
                if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE || 
                    event.keyboard.keycode == ALLEGRO_KEY_ENTER) {
                    currentState = MENU;
                }
            }
        }

        // Evento: movimiento del mouse
        if (event.type == ALLEGRO_EVENT_MOUSE_AXES) {
            mouse_x = event.mouse.x;
            mouse_y = event.mouse.y;
        }

        // Evento: click del mouse
        if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            if (currentState == MENU) {
                // Click en botón START GAME
                if (isMouseOverButton(startButton, mouse_x, mouse_y)) {
                    currentState = ENTER_NAME;  // Ir a pantalla de entrada de nombre
                    playerName = "";  // Limpiar nombre anterior
                }
                // Click en botón RANKING
                if (isMouseOverButton(rankingButton, mouse_x, mouse_y)) {
                    currentState = RANKING;
                    rankings = loadScores();  // Recargar puntuaciones al abrir
                }
                // Click en botón QUIT
                if (isMouseOverButton(quitButton, mouse_x, mouse_y)) {
                    running = false;
                }
            }
        }

        // Dibujar pantalla
        if (redraw && al_is_event_queue_empty(event_queue)) {
            redraw = false;

            if (currentState == MENU) {
                // ========== DIBUJAR MENÚ ==========
                
                // Dibujar fondo del menú (imagen o color)
                if (menu_background) {
                    // Dibujar imagen escalada a la pantalla
                    al_draw_scaled_bitmap(menu_background,
                        0, 0, al_get_bitmap_width(menu_background), al_get_bitmap_height(menu_background),
                        0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
                } else {
                    // Fondo de respaldo si no hay imagen
                    al_clear_to_color(al_map_rgb(20, 20, 40));
                    al_draw_filled_rectangle(0, 0, SCREEN_WIDTH, 80, al_map_rgb(180, 50, 50));
                    al_draw_text(font_title, al_map_rgb(255, 255, 255),
                        SCREEN_WIDTH / 2, 30,
                        ALLEGRO_ALIGN_CENTER, "SUSHI DEFENDER");
                }

                // Dibujar botones
                drawButton(startButton, font_text);
                drawButton(rankingButton, font_text);
                drawButton(quitButton, font_text);

                // Dibujar créditos
                al_draw_text(font_text, al_map_rgb(255, 255, 255),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT - 30,
                    ALLEGRO_ALIGN_CENTER, "Daniel Acuna & Sebastian");

            } else if (currentState == PLAYING) {
                // ========== DIBUJAR JUEGO ==========
                
                // Dibujar fondo del juego (imagen o color)
                if (game_background) {
                    // Dibujar imagen escalada a la pantalla
                    al_draw_scaled_bitmap(game_background,
                        0, 0, al_get_bitmap_width(game_background), al_get_bitmap_height(game_background),
                        0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
                } else {
                    // Limpiar pantalla con color de fondo si no hay imagen
                    al_clear_to_color(al_map_rgb(20, 20, 40));
                }

                // Dibujar rectángulo decorativo superior (barra de información)
                al_draw_filled_rectangle(0, 0, SCREEN_WIDTH, 60, al_map_rgb(180, 50, 50));

                // Dibujar título del juego
                al_draw_text(font_title, al_map_rgb(255, 255, 255),
                    SCREEN_WIDTH / 2, 20,
                    ALLEGRO_ALIGN_CENTER, "SUSHI DEFENDER");
                
                // Dibujar nombre del jugador y vidas en la esquina superior izquierda
                char lives_text[100];
                sprintf_s(lives_text, sizeof(lives_text), "%s - VIDAS: %d", playerName.c_str(), lives);
                al_draw_text(font_text, al_map_rgb(255, 100, 100),
                    20, 20,
                    ALLEGRO_ALIGN_LEFT, lives_text);
                
                // Dibujar puntuación en la esquina superior derecha
                char score_text[50];
                sprintf_s(score_text, sizeof(score_text), "PUNTOS: %d", score);
                al_draw_text(font_text, al_map_rgb(255, 255, 100),
                    SCREEN_WIDTH - 20, 20,
                    ALLEGRO_ALIGN_RIGHT, score_text);

                // Dibujar instrucciones
                al_draw_text(font_text, al_map_rgb(200, 200, 200),
                    SCREEN_WIDTH / 2, 100,
                    ALLEGRO_ALIGN_CENTER, "Flechas <- -> para mover | Flecha ARRIBA para disparar");

                // Dibujar línea de la barra de sushi (donde el jugador defiende)
                al_draw_filled_rectangle(0, SCREEN_HEIGHT - 120, SCREEN_WIDTH, SCREEN_HEIGHT - 115, 
                    al_map_rgb(139, 69, 19));

                // Dibujar el jugador (chef)
                player->Draw();
                
                // Dibujar todos los cuchillos
                for (Knife* knife : knives) {
                    knife->Draw();
                }
                
                // Dibujar todos los enemigos (ratas)
                for (Enemy* enemy : enemies) {
                    enemy->Draw();
                }
                
                // Mensaje de controles
                al_draw_text(font_text, al_map_rgb(150, 150, 150),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT - 30,
                    ALLEGRO_ALIGN_CENTER, "Presiona ESC para salir");
                    
            } else if (currentState == GAME_OVER) {
                // ========== DIBUJAR GAME OVER ==========
                
                // Dibujar imagen de fondo de Game Over
                if (gameover_background) {
                    // Dibujar imagen escalada a la pantalla
                    al_draw_scaled_bitmap(gameover_background,
                        0, 0, al_get_bitmap_width(gameover_background), al_get_bitmap_height(gameover_background),
                        0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
                } else {
                    // Fondo de respaldo si no hay imagen
                    al_clear_to_color(al_map_rgb(20, 20, 40));
                    
                    // Dibujar rectángulo decorativo superior (barra roja)
                    al_draw_filled_rectangle(0, 0, SCREEN_WIDTH, 80, al_map_rgb(180, 50, 50));
                    
                    // Dibujar título de Game Over
                    al_draw_text(font_title, al_map_rgb(255, 50, 50),
                        SCREEN_WIDTH / 2, 30,
                        ALLEGRO_ALIGN_CENTER, "GAME OVER");
                }
                
                // Dibujar nombre del jugador
                char player_name_text[100];
                sprintf_s(player_name_text, sizeof(player_name_text), "%s", playerName.c_str());
                al_draw_text(font_title, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2 + 2, SCREEN_HEIGHT / 2 - 12,
                    ALLEGRO_ALIGN_CENTER, player_name_text);
                al_draw_text(font_title, al_map_rgb(255, 255, 255),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 14,
                    ALLEGRO_ALIGN_CENTER, player_name_text);
                
                // Dibujar puntuación final con sombra para mejor legibilidad
                char final_score_text[100];
                sprintf_s(final_score_text, sizeof(final_score_text), "Puntuacion Final: %d", score);
                
                // Sombra del texto
                al_draw_text(font_title, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2 + 2, SCREEN_HEIGHT / 2 + 52,
                    ALLEGRO_ALIGN_CENTER, final_score_text);
                // Texto principal
                al_draw_text(font_title, al_map_rgb(255, 255, 100),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 50,
                    ALLEGRO_ALIGN_CENTER, final_score_text);
                
                // Dibujar mensaje de reinicio con sombra
                al_draw_text(font_text, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2 + 2, SCREEN_HEIGHT / 2 + 102,
                    ALLEGRO_ALIGN_CENTER, "Presiona ENTER para volver al menu");
                al_draw_text(font_text, al_map_rgb(255, 255, 255),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 100,
                    ALLEGRO_ALIGN_CENTER, "Presiona ENTER para volver al menu");
                
                // Dibujar mensaje de salida con sombra
                al_draw_text(font_text, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2 + 2, SCREEN_HEIGHT / 2 + 132,
                    ALLEGRO_ALIGN_CENTER, "Presiona ESC para salir");
                al_draw_text(font_text, al_map_rgb(200, 200, 200),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 130,
                    ALLEGRO_ALIGN_CENTER, "Presiona ESC para salir");
                    
            } else if (currentState == ENTER_NAME) {
                // ========== PANTALLA DE ENTRADA DE NOMBRE ==========
                
                // Dibujar imagen de fondo de formulario
                if (form_background) {
                    // Dibujar imagen escalada a la pantalla
                    al_draw_scaled_bitmap(form_background,
                        0, 0, al_get_bitmap_width(form_background), al_get_bitmap_height(form_background),
                        0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
                } else {
                    // Fondo de respaldo si no hay imagen
                    al_clear_to_color(al_map_rgb(20, 20, 40));
                    
                    // Dibujar rectángulo decorativo superior (barra roja)
                    al_draw_filled_rectangle(0, 0, SCREEN_WIDTH, 80, al_map_rgb(180, 50, 50));
                }
                
                // Dibujar título en negro
                al_draw_text(font_title, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2, 150,
                    ALLEGRO_ALIGN_CENTER, "BIENVENIDO!");
                
                // Mensaje de bienvenida en negro
                al_draw_text(font_text, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 60,
                    ALLEGRO_ALIGN_CENTER, "Preparate para defender el sushi");
                
                // Instrucción en negro
                al_draw_text(font_text, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 10,
                    ALLEGRO_ALIGN_CENTER, "Ingresa tu nombre:");
                
                // Dibujar caja de texto
                al_draw_filled_rectangle(SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 + 30,
                    SCREEN_WIDTH / 2 + 150, SCREEN_HEIGHT / 2 + 70,
                    al_map_rgb(255, 255, 255));
                al_draw_rectangle(SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 + 30,
                    SCREEN_WIDTH / 2 + 150, SCREEN_HEIGHT / 2 + 70,
                    al_map_rgb(0, 0, 0), 3);
                
                // Dibujar nombre ingresado
                std::string displayName = playerName + "_";  // Añadir cursor
                al_draw_text(font_text, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 40,
                    ALLEGRO_ALIGN_CENTER, displayName.c_str());
                
                // Instrucciones en negro
                al_draw_text(font_text, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 110,
                    ALLEGRO_ALIGN_CENTER, "Presiona ENTER para comenzar");
                al_draw_text(font_text, al_map_rgb(0, 0, 0),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 135,
                    ALLEGRO_ALIGN_CENTER, "BACKSPACE para borrar");
                    
            } else if (currentState == RANKING) {
                // ========== PANTALLA DE RANKING ==========
                
                // Dibujar imagen de fondo de Ranking
                if (ranking_background) {
                    // Dibujar imagen escalada a la pantalla
                    al_draw_scaled_bitmap(ranking_background,
                        0, 0, al_get_bitmap_width(ranking_background), al_get_bitmap_height(ranking_background),
                        0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
                } else {
                    // Fondo de respaldo si no hay imagen
                    al_clear_to_color(al_map_rgb(20, 20, 40));
                    
                    // Dibujar rectángulo decorativo superior (barra roja)
                    al_draw_filled_rectangle(0, 0, SCREEN_WIDTH, 80, al_map_rgb(180, 50, 50));
                    
                    // Dibujar título
                    al_draw_text(font_title, al_map_rgb(255, 255, 100),
                        SCREEN_WIDTH / 2, 30,
                        ALLEGRO_ALIGN_CENTER, "RANKING");
                }
                
                // Dibujar lista de mejores puntuaciones
                int y_offset = 250;  // Movido más abajo
                int position = 1;
                
                for (const auto& entry : rankings) {
                    char rank_text[100];
                    sprintf_s(rank_text, sizeof(rank_text), "%d.  %s - %d pts", 
                        position, entry.name.c_str(), entry.score);
                    
                    // Todas las letras en negro para mejor contraste
                    ALLEGRO_COLOR text_color = al_map_rgb(0, 0, 0);  // Negro
                    
                    // Texto principal en negro
                    al_draw_text(font_title, text_color,
                        SCREEN_WIDTH / 2, y_offset,
                        ALLEGRO_ALIGN_CENTER, rank_text);
                    
                    y_offset += 45;  // Espaciado entre líneas
                    position++;
                    
                    if (position > MAX_RANKINGS) break;
                }
                
                // Si no hay puntuaciones
                if (rankings.empty()) {
                    al_draw_text(font_text, al_map_rgb(200, 200, 200),
                        SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2,
                        ALLEGRO_ALIGN_CENTER, "No hay puntuaciones aun...");
                }
                
                // Instrucciones
                al_draw_text(font_text, al_map_rgb(255, 255, 255),
                    SCREEN_WIDTH / 2, SCREEN_HEIGHT - 50,
                    ALLEGRO_ALIGN_CENTER, "Presiona ENTER o ESC para volver al menu");
            }

            // Actualizar pantalla
            al_flip_display();
        }
    }

    // ==================== LIMPIEZA Y CIERRE ====================
    
    // Liberar memoria de todos los cuchillos
    for (Knife* knife : knives) {
        delete knife;
    }
    knives.clear();
    
    // Liberar memoria de todos los enemigos
    for (Enemy* enemy : enemies) {
        delete enemy;
    }
    enemies.clear();
    
    delete player;  // Liberar memoria del jugador
    
    if (menu_background) {
        al_destroy_bitmap(menu_background);
    }
    if (game_background) {
        al_destroy_bitmap(game_background);
    }
    if (knife_sprite) {
        al_destroy_bitmap(knife_sprite);
    }
    if (rat_sprite) {
        al_destroy_bitmap(rat_sprite);
    }
    if (gameover_background) {
        al_destroy_bitmap(gameover_background);
    }
    if (ranking_background) {
        al_destroy_bitmap(ranking_background);
    }
    if (form_background) {
        al_destroy_bitmap(form_background);
    }
    al_destroy_font(font_title);
    al_destroy_font(font_text);
    al_destroy_event_queue(event_queue);
    al_destroy_timer(timer);
    al_destroy_display(display);

    return 0;
}

