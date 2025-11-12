#include "Enemy.h"
#include <allegro5/allegro_primitives.h>

// Constructor
Enemy::Enemy(float startX, float startY, ALLEGRO_BITMAP* enemy_sprite, float sprite_scale, float screenH) {
    x = startX;
    y = startY;
    speed = 2.0f;  // Velocidad de caída del enemigo
    sprite = enemy_sprite;
    scale = sprite_scale;
    active = true;
    screen_height = screenH;
    
    // Calcular dimensiones escaladas
    if (sprite) {
        float original_width = al_get_bitmap_width(sprite);
        float original_height = al_get_bitmap_height(sprite);
        width = original_width * scale;
        height = original_height * scale;
        
        // Hitbox de colisión más pequeño (60% del tamaño del sprite)
        // Esto elimina los espacios transparentes alrededor de la rata
        collision_width = width * 0.6f;
        collision_height = height * 0.6f;
    } else {
        width = 30.0f;   // Tamaño por defecto
        height = 30.0f;
        collision_width = width * 0.6f;
        collision_height = height * 0.6f;
    }
}

// Destructor
Enemy::~Enemy() {
    // No destruimos el sprite porque es compartido entre todos los enemigos
}

// Actualizar posición del enemigo
void Enemy::Update() {
    if (active) {
        y += speed;  // Mover hacia abajo
        
        // Desactivar si sale de la pantalla (parte inferior)
        if (y > screen_height) {
            active = false;
        }
    }
}

// Dibujar el enemigo
void Enemy::Draw() {
    if (active && sprite) {
        // Dibujar el sprite escalado
        al_draw_scaled_bitmap(sprite,
            0, 0,                                    // Origen en el sprite
            al_get_bitmap_width(sprite),             // Ancho original
            al_get_bitmap_height(sprite),            // Alto original
            x, y,                                    // Posición en pantalla
            width, height,                           // Tamaño escalado
            0);                                      // Sin flip
    } else if (active) {
        // Si no hay sprite, dibujar un círculo simple (rata simplificada)
        al_draw_filled_circle(x + width/2, y + height/2, width/2, al_map_rgb(80, 80, 80));
        al_draw_circle(x + width/2, y + height/2, width/2, al_map_rgb(50, 50, 50), 2);
    }
}

// Verificar si el enemigo está fuera de la pantalla
bool Enemy::IsOffScreen() {
    return !active;
}

