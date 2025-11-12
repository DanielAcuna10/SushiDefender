#include "Player.h"
#include <allegro5/allegro_image.h>

// Constructor
Player::Player(float startX, float startY, float screenW, float screenH) {
    x = startX;
    y = startY;
    speed = 20.0f;
    width = 10.0f;   // Tamaño por defecto para colisiones
    height = 10.0f;
    draw_width = 10.0f;  // Tamaño visual por defecto
    draw_height = 10.0f;
    scale = 0.5f;    // Escala por defecto (50% del tamaño original)
    sprite = nullptr;
    screen_width = screenW;
    screen_height = screenH;
}

// Destructor
Player::~Player() {
    if (sprite) {
        al_destroy_bitmap(sprite);
    }
}

// Mover a la izquierda
void Player::MoveLeft() {
    x -= speed;
    
    // Limitar al borde izquierdo
    if (x < 0) {
        x = 0;
    }
}

// Mover a la derecha
void Player::MoveRight() {
    x += speed;
    
    // Limitar al borde derecho (usar draw_width para límites visuales)
    if (x + draw_width > screen_width) {
        x = screen_width - draw_width;
    }
}

// Actualizar lógica del jugador
void Player::Update() {
    // Aquí se pueden agregar más actualizaciones en el futuro
    // Por ejemplo: animaciones, colisiones, etc.
}

// Dibujar el jugador
void Player::Draw() {
    if (sprite) {
        // Si hay sprite, dibujarlo escalado
        al_draw_scaled_bitmap(sprite,
            0, 0,                                    // Origen en el sprite
            al_get_bitmap_width(sprite),             // Ancho original
            al_get_bitmap_height(sprite),            // Alto original
            x, y,                                    // Posición en pantalla
            draw_width, draw_height,                 // Tamaño escalado
            0);                                      // Sin flip
    } else {
        // Si no hay sprite, dibujar un rectángulo (chef simplificado)
        // Cuerpo (blanco - uniforme de chef)
        al_draw_filled_rectangle(x + 12, y + 24, x + 52, y + 60, al_map_rgb(255, 255, 255));
        
        // Cabeza (tono piel)
        al_draw_filled_circle(x + 32, y + 16, 12, al_map_rgb(255, 220, 177));
        
        // Gorro de chef (blanco)
        al_draw_filled_rectangle(x + 20, y + 4, x + 44, y + 12, al_map_rgb(255, 255, 255));
        al_draw_filled_circle(x + 32, y + 2, 14, al_map_rgb(255, 255, 255));
        
        // Bigote
        al_draw_filled_rectangle(x + 26, y + 20, x + 38, y + 23, al_map_rgb(80, 50, 30));
        
        // Brazos
        al_draw_filled_rectangle(x + 4, y + 30, x + 12, y + 50, al_map_rgb(255, 220, 177));
        al_draw_filled_rectangle(x + 52, y + 30, x + 60, y + 50, al_map_rgb(255, 220, 177));
        
        // Borde para mejor visibilidad
        al_draw_rectangle(x + 12, y + 24, x + 52, y + 60, al_map_rgb(200, 200, 200), 2);
    }
}

// Cargar sprite del jugador
bool Player::LoadSprite(const char* filepath) {
    sprite = al_load_bitmap(filepath);
    
    if (sprite) {
        // Calcular dimensiones escaladas
        float original_width = al_get_bitmap_width(sprite);
        float original_height = al_get_bitmap_height(sprite);
        
        draw_width = original_width * scale;
        draw_height = original_height * scale;
        
        // Usar las dimensiones escaladas para colisiones también
        width = draw_width;
        height = draw_height;
        
        return true;
    }
    
    return false;
}

// Establecer escala del sprite
void Player::SetScale(float new_scale) {
    scale = new_scale;
    
    // Si ya hay un sprite cargado, recalcular dimensiones
    if (sprite) {
        float original_width = al_get_bitmap_width(sprite);
        float original_height = al_get_bitmap_height(sprite);
        
        draw_width = original_width * scale;
        draw_height = original_height * scale;
        
        width = draw_width;
        height = draw_height;
    }
}

