#pragma once
#include <allegro5/allegro.h>

class Enemy {
private:
    float x, y;              // Posición del enemigo
    float speed;             // Velocidad de caída
    float width, height;     // Dimensiones visuales del enemigo
    float collision_width, collision_height; // Dimensiones del hitbox (más pequeñas)
    ALLEGRO_BITMAP* sprite;  // Sprite del enemigo
    bool active;             // Si el enemigo está activo en la pantalla
    float scale;             // Factor de escala para el sprite
    float screen_height;     // Alto de la pantalla para detectar cuando sale
    
public:
    // Constructor
    Enemy(float startX, float startY, ALLEGRO_BITMAP* enemy_sprite, float sprite_scale, float screenH);
    
    // Destructor (no destruye el sprite porque es compartido)
    ~Enemy();
    
    // Actualizar posición del enemigo
    void Update();
    
    // Dibujar el enemigo
    void Draw();
    
    // Verificar si el enemigo está fuera de la pantalla
    bool IsOffScreen();
    
    // Getters
    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetWidth() const { return width; }
    float GetHeight() const { return height; }
    
    // Getters para el hitbox de colisión (centrado en el sprite)
    float GetCollisionX() const { return x + (width - collision_width) / 2; }
    float GetCollisionY() const { return y + (height - collision_height) / 2; }
    float GetCollisionWidth() const { return collision_width; }
    float GetCollisionHeight() const { return collision_height; }
    
    bool IsActive() const { return active; }
    
    // Desactivar el enemigo
    void Deactivate() { active = false; }
};

