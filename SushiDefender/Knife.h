#pragma once
#include <allegro5/allegro.h>

class Knife {
private:
    float x, y;              // Posición del cuchillo
    float speed;             // Velocidad de movimiento vertical
    float width, height;     // Dimensiones del cuchillo
    ALLEGRO_BITMAP* sprite;  // Sprite del cuchillo
    bool active;             // Si el cuchillo está activo en la pantalla
    float scale;             // Factor de escala para el sprite
    
public:
    // Constructor
    Knife(float startX, float startY, ALLEGRO_BITMAP* knife_sprite, float sprite_scale = 0.15f);
    
    // Destructor (no destruye el sprite porque es compartido)
    ~Knife();
    
    // Actualizar posición del cuchillo
    void Update();
    
    // Dibujar el cuchillo
    void Draw();
    
    // Verificar si el cuchillo está fuera de la pantalla
    bool IsOffScreen();
    
    // Getters
    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetWidth() const { return width; }
    float GetHeight() const { return height; }
    bool IsActive() const { return active; }
    
    // Desactivar el cuchillo
    void Deactivate() { active = false; }
};

