# 🎨 Assets de Sushi Defender

Esta carpeta contiene todos los recursos multimedia del juego.

## 📂 Estructura de carpetas

### `/images` - Imágenes y sprites
Coloca aquí los archivos PNG o JPG:
- `player.png` - Sprite del chef (jugador)
- `enemy_mouse.png` - Sprite del ratón enemigo
- `enemy_cockroach.png` - Sprite de la cucaracha enemiga
- `knife.png` - Sprite del cuchillo (proyectil)
- `background.png` - Imagen de fondo del juego
- `menu_background.png` - Fondo del menú (opcional)

**Tamaños recomendados:**
- Jugador: 64x64 píxeles
- Enemigos: 48x48 píxeles
- Cuchillo: 32x32 píxeles
- Fondo: 800x600 píxeles

### `/sounds` - Audio y música
Coloca aquí los archivos de audio (WAV, OGG, MP3):
- `background_music.ogg` - Música de fondo del juego
- `shoot.wav` - Efecto de disparo
- `explosion.wav` - Efecto de eliminación de enemigo
- `game_over.wav` - Sonido de derrota
- `level_up.wav` - Sonido al subir de nivel (opcional)

### `/fonts` - Fuentes TTF
Coloca aquí archivos de fuente TrueType:
- `game_font.ttf` - Fuente principal del juego

## 🔍 Cómo cargar los assets en el código

```cpp
// Cargar imagen
ALLEGRO_BITMAP* player_sprite = al_load_bitmap("assets/images/player.png");

// Cargar fuente
ALLEGRO_FONT* font = al_load_ttf_font("assets/fonts/game_font.ttf", 24, 0);

// Cargar sonido
ALLEGRO_SAMPLE* sound = al_load_sample("assets/sounds/shoot.wav");
```

## 📝 Notas importantes

1. Las rutas son **relativas** al ejecutable (.exe)
2. El ejecutable se genera en `x64/Debug/` o `x64/Release/`
3. Asegúrate de que las carpetas de assets sean accesibles desde el ejecutable
4. Puedes usar recursos temporales (rectángulos de colores) mientras no tengas los sprites finales

## 🎨 Recursos gratuitos recomendados

- **OpenGameArt.org** - Sprites y sonidos libres
- **Kenney.nl** - Asset packs gratuitos
- **FreeSFX.co.uk** - Efectos de sonido
- **Google Fonts** - Fuentes gratuitas

