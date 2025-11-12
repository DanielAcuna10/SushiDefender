#include "Knife.h"
#include <allegro5/allegro_primitives.h>

// Constructor
Knife::Knife(float startX, float startY, ALLEGRO_BITMAP* knife_sprite, float sprite_scale) {
    x = startX;
    y = startY;
    speed = 8.0f;  // Velocidad del cuchillo hacia arriba
    sprite = knife_sprite;
    scale = sprite_scale;
    active = true;
    
    // Calcular dimensiones escaladas
    if (sprite) {
        float original_width = al_get_bitmap_width(sprite);
        float original_height = al_get_bitmap_height(sprite);
        width = original_width * scale;
        height = original_height * scale;
    } else {
        width = 10.0f;
        height = 20.0f;
    }
}

// Destructor
Knife::~Knife() {
    // No destruimos el sprite porque es compartido entre todos los cuchillos
}

// Actualizar posición del cuchillo
void Knife::Update() {
    if (active) {
        y -= speed;  // Mover hacia arriba
        
        // Desactivar si sale de la pantalla
        if (y + height < 0) {
            active = false;
        }
    }
}

// Dibujar el cuchillo
void Knife::Draw() {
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
        // Si no hay sprite, dibujar un rectángulo simple
        al_draw_filled_rectangle(x, y, x + width, y + height, al_map_rgb(200, 200, 200));
        al_draw_rectangle(x, y, x + width, y + height, al_map_rgb(150, 150, 150), 1);
    }
}

// Verificar si el cuchillo está fuera de la pantalla
bool Knife::IsOffScreen() {
    return !active;
}

