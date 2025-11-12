#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>

class Player {
private:
    float x, y;              // Posición del jugador
    float speed;             // Velocidad de movimiento
    float width, height;     // Dimensiones del jugador (para colisiones)
    float draw_width, draw_height;  // Dimensiones para dibujar (escaladas)
    ALLEGRO_BITMAP* sprite;  // Sprite del jugador (puede ser nullptr)
    float scale;             // Factor de escala para el sprite
    
    // Límites de la pantalla
    float screen_width;
    float screen_height;

public:
    // Constructor
    Player(float startX, float startY, float screenW, float screenH);
    
    // Destructor
    ~Player();
    
    // Métodos de movimiento
    void MoveLeft();
    void MoveRight();
    
    // Actualizar lógica del jugador
    void Update();
    
    // Dibujar el jugador
    void Draw();
    
    // Cargar sprite (opcional)
    bool LoadSprite(const char* filepath);
    
    // Establecer escala del sprite
    void SetScale(float new_scale);
    
    // Getters
    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetWidth() const { return width; }
    float GetHeight() const { return height; }
};

