#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <string>

// ===== CUSTOMIZATION SECTION - EDIT THESE VALUES =====
const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 400;

// Player settings
const int PLAYER_WIDTH = 32;  // Adjusted for sprite size
const int PLAYER_HEIGHT = 32;
const int PLAYER_FRAME_COUNT = 13;  // Number of frames in sprite sheet
const int ANIMATION_SPEED = 5;  // Frames to wait before switching sprite

// Obstacle colors - used if no image
const SDL_Color OBSTACLE_COLOR = {220, 20, 60, 255}; // Crimson
const int OBSTACLE_WIDTH = 30;
const int OBSTACLE_HEIGHT = 50;

// Ground and background colors (fallback if images don't load)
const SDL_Color GROUND_COLOR = {139, 69, 19, 255}; // Brown
const SDL_Color BG_COLOR = {135, 206, 235, 255}; // Sky Blue
const SDL_Color TEXT_COLOR = {0, 0, 0, 255}; // Black

// Game physics
const float GRAVITY = 0.8f;
const float JUMP_STRENGTH = -15.0f;
const int GROUND_HEIGHT = 50;
const float INITIAL_GAME_SPEED = 5.0f;
const float SPEED_INCREMENT = 0.0005f;
const float MAX_GAME_SPEED = 12.0f;
const int OBSTACLE_SPAWN_DISTANCE = 400;
// ===== END CUSTOMIZATION SECTION =====

class ParallaxLayer {
public:
    SDL_Texture* texture;
    float x1, x2;
    float scrollSpeed;
    int width, height;
    
    ParallaxLayer(SDL_Texture* tex, float speed, SDL_Renderer* renderer) {
        texture = tex;
        scrollSpeed = speed;
        x1 = 0;
        
        if (texture) {
            SDL_QueryTexture(texture, NULL ,NULL, &width, &height);
            x2 = width;
        } else {
            width = SCREEN_WIDTH;
            height = SCREEN_HEIGHT;
            x2 = width;
        }
    }
    
    void update(float gameSpeed) {
        float speed = gameSpeed * scrollSpeed;
        x1 -= speed;
        x2 -= speed;
        
        if (x1 + width <= 0) x1 = x2 + width;
        if (x2 + width <= 0) x2 = x1 + width;
    }
    
    void render(SDL_Renderer* renderer) {
        if (texture) {
            SDL_Rect dest1 = {(int)x1, 0, width, SCREEN_HEIGHT};
            SDL_Rect dest2 = {(int)x2, 0, width, SCREEN_HEIGHT};
            SDL_RenderCopy(renderer, texture, NULL, &dest1);
            SDL_RenderCopy(renderer, texture, NULL, &dest2);
        }
    }
};

class Player {
public:
    float x, y;
    float velocityY;
    int width, height;
    bool isJumping;
    SDL_Texture* texture;
    int currentFrame;
    int frameCounter;
    
    Player(float startX, float startY, SDL_Texture* tex = nullptr) {
        x = startX;
        y = startY;
        velocityY = 0;
        width = PLAYER_WIDTH;
        height = PLAYER_HEIGHT;
        isJumping = false;
        texture = tex;
        currentFrame = 0;
        frameCounter = 0;
    }
    
    
    void reset(float startX, float startY) {
        x = startX;
        y = startY;
        velocityY = 0;
        isJumping = false;
        currentFrame = 0;
        frameCounter = 0;
    }
    
    void jump() {
        if (!isJumping) {
            velocityY = JUMP_STRENGTH;
            isJumping = true;
        }
    }
    
    void update() {
        velocityY += GRAVITY;
        y += velocityY;

        if (y + height >= SCREEN_HEIGHT - GROUND_HEIGHT) {
            y = SCREEN_HEIGHT - GROUND_HEIGHT - height;
            velocityY = 0;
            isJumping = false;
        }
        
        // Animate sprite
        frameCounter++;
        if (frameCounter >= ANIMATION_SPEED) {
            frameCounter = 0;
            currentFrame = (currentFrame + 1) % PLAYER_FRAME_COUNT;
        }
    }
    
    SDL_Rect getRect() {
        return {(int)x, (int)y, width, height};
    }
    
    void render(SDL_Renderer* renderer) {
        if (texture) {
            // Calculate source rectangle from sprite sheet
            SDL_Rect srcRect = {currentFrame * 32, 0, 32, 32};
            SDL_Rect destRect = getRect();
            SDL_RenderCopy(renderer, texture, &srcRect, &destRect);
        } else {
            // Fallback: draw colored rectangle (only log once per game)
            static bool loggedOnce = false;
            if (!loggedOnce) {
                SDL_Log("Warning: Player texture is NULL, using fallback");
                loggedOnce = true;
            }
            // Player player(100, SCREEN_HEIGHT - GROUND_HEIGHT - PLAYER_HEIGHT, playerTexture);
        }
    }
};

class Obstacle {
public:
    float x, y;
    int width, height;
    float speed;
    
    Obstacle(float startX, float gameSpeed) {
        x = startX;
        width = OBSTACLE_WIDTH;
        height = OBSTACLE_HEIGHT;
        y = SCREEN_HEIGHT - GROUND_HEIGHT - height;
        speed = gameSpeed;
    }
    
    void update() {
        x -= speed;
    }
    
    bool isOffScreen() {
        return x + width < 0;
    }
    
    SDL_Rect getRect() {
        return {(int)x, (int)y, width, height};
    }
};

bool checkCollision(SDL_Rect a, SDL_Rect b) {
    return SDL_HasIntersection(&a, &b);
}

SDL_Texture* loadTexture(const char* path, SDL_Renderer* renderer) {
    SDL_Texture* texture = IMG_LoadTexture(renderer, path);
    SDL_Log("Loading texture from %s: %p", path, texture);
    return texture ;
}

#undef main
int main(int argc, char* argv[]) {
    srand(time(NULL));
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }
    
    if (TTF_Init() == -1) {
        SDL_Log("SDL_ttf could not initialize! TTF_Error: %s\n", TTF_GetError());
        return 1;
    }
    
    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        SDL_Log("SDL_image could not initialize! IMG_Error: %s\n", IMG_GetError());
    }
    
    SDL_Window* window = SDL_CreateWindow(
        "Infinite Runner Game - Parallax Scrolling",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    
    if (!window) {
        SDL_Log("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }
    
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        SDL_Log("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }
    
    TTF_Font* font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 24);
    if (!font) {
        font = TTF_OpenFont("C:\\Windows\\Fonts\\arial.ttf", 24);
        if (!font) {
            SDL_Log("Failed to load font! TTF_Error: %s\n", TTF_GetError());
        }
    }
    
    // Load background textures
    SDL_Texture* bgGradient = loadTexture("bg_gradient.png", renderer);
    SDL_Texture* sky = loadTexture("sky.png", renderer);
    SDL_Texture* buildingsFar = loadTexture("buildings_far.png", renderer);
    SDL_Texture* buildingsMid = loadTexture("buildings_mid.png", renderer);
    SDL_Texture* trees = loadTexture("trees.png", renderer);
    SDL_Texture* platform = loadTexture("platform.png", renderer);
    
    // Load player sprite
    SDL_Texture* playerTexture = loadTexture("player.png", renderer);
    if (!playerTexture) {
        SDL_Log("Warning: Could not load player sprite, using fallback rectangle");
    }
    
    // Debug output
    SDL_Log("Loaded textures: bg=%p sky=%p far=%p mid=%p trees=%p platform=%p player=%p", 
            bgGradient, sky, buildingsFar, buildingsMid, trees, platform, playerTexture);
    
    // Create parallax layers (slower speed = farther away)
    std::vector<ParallaxLayer*> layers;
    if (bgGradient) layers.push_back(new ParallaxLayer(bgGradient, 0.1f, renderer));
    if (sky) layers.push_back(new ParallaxLayer(sky, 0.2f, renderer));
    if (buildingsFar) layers.push_back(new ParallaxLayer(buildingsFar, 0.3f, renderer));
    if (buildingsMid) layers.push_back(new ParallaxLayer(buildingsMid, 0.5f, renderer));
    if (trees) layers.push_back(new ParallaxLayer(trees, 0.7f, renderer));
    if (platform) layers.push_back(new ParallaxLayer(platform, 1.0f, renderer));
    
    SDL_Log("Creating player with texture: %p", playerTexture);
    Player player(100, SCREEN_HEIGHT - GROUND_HEIGHT - PLAYER_HEIGHT, playerTexture);
    SDL_Log("Player created. Player.texture is now: %p", player.texture);
    
    std::vector<Obstacle> obstacles;
    
    bool running = true;
    bool gameOver = false;
    SDL_Event event;
    Uint32 lastTime = SDL_GetTicks();
    int score = 0;
    int nextObstacleDistance = OBSTACLE_SPAWN_DISTANCE;
    float currentGameSpeed = INITIAL_GAME_SPEED;
    
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_SPACE || 
                    event.key.keysym.sym == SDLK_UP) {
                    if (!gameOver) {
                        player.jump();
                    } else {
                        gameOver = false;
                        score = 0;
                        obstacles.clear();
                        player = Player(100, SCREEN_HEIGHT - GROUND_HEIGHT - PLAYER_HEIGHT,playerTexture);
                        nextObstacleDistance = OBSTACLE_SPAWN_DISTANCE;
                        currentGameSpeed = INITIAL_GAME_SPEED;
                    }
                }
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
            }
        }
        
        if (!gameOver) {
            player.update();
            
            if (currentGameSpeed < MAX_GAME_SPEED) {
                currentGameSpeed += SPEED_INCREMENT;
            }
            
            // Update parallax layers
            for (auto layer : layers) {
                layer->update(currentGameSpeed);
            }
            
            nextObstacleDistance -= currentGameSpeed;
            if (nextObstacleDistance <= 0) {
                obstacles.push_back(Obstacle(SCREEN_WIDTH, currentGameSpeed));
                nextObstacleDistance = OBSTACLE_SPAWN_DISTANCE + (rand() % 200);
            }
            
            for (auto& obstacle : obstacles) {
                obstacle.update();
            }
            
            for (auto it = obstacles.begin(); it != obstacles.end();) {
                if (it->isOffScreen()) {
                    it = obstacles.erase(it);
                    score += 10;
                } else {
                    ++it;
                }
            }
            
            for (auto& obstacle : obstacles) {
                if (checkCollision(player.getRect(), obstacle.getRect())) {
                    gameOver = true;
                }
            }
        }
        
        // Render
        SDL_SetRenderDrawColor(renderer, BG_COLOR.r, BG_COLOR.g, BG_COLOR.b, 255);
        SDL_RenderClear(renderer);
        
        // Render parallax layers
        for (auto layer : layers) {
            layer->render(renderer);
        }
        
        player.render(renderer);
        
        // Draw ground if no platform image
        if (!platform) {
            SDL_SetRenderDrawColor(renderer, GROUND_COLOR.r, GROUND_COLOR.g, GROUND_COLOR.b, 255);
            SDL_Rect groundRect = {0, SCREEN_HEIGHT - GROUND_HEIGHT, SCREEN_WIDTH, GROUND_HEIGHT};
            SDL_RenderFillRect(renderer, &groundRect);
        }
        
        // Draw player with animation
        static bool checkedOnce = false;
        if (!checkedOnce) {
            SDL_Log("First frame render. Player texture: %p", player.texture);
            
            if (player.texture) {
                int w, h;
                SDL_Texture* playerTexture = loadTexture("player.png", renderer);
                SDL_Log("Reloaded player texture: %p", playerTexture);
                SDL_QueryTexture(player.texture, NULL, NULL, &w, &h);
                SDL_Log("Texture dimensions: %dx%d", w, h);
                
            }else{
                SDL_Texture* playerTexture = loadTexture("player.png", renderer);
                SDL_Log("Reloaded player texture: %p", playerTexture);
            }
            checkedOnce = true; 
        }
        player.render(renderer);
        
        // Draw obstacles
        SDL_SetRenderDrawColor(renderer, OBSTACLE_COLOR.r, OBSTACLE_COLOR.g, OBSTACLE_COLOR.b, 255);
        for (auto& obstacle : obstacles) {
            SDL_Rect obstacleRect = obstacle.getRect();
            SDL_RenderFillRect(renderer, &obstacleRect);
        }
        
        // Draw score
        if (font) {
            std::string scoreText = "Score: " + std::to_string(score);
            SDL_Surface* surface = TTF_RenderText_Solid(font, scoreText.c_str(), TEXT_COLOR);
            if (surface) {
                SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
                SDL_Rect textRect = {10, 10, surface->w, surface->h};
                SDL_RenderCopy(renderer, texture, NULL, &textRect);
                SDL_DestroyTexture(texture);
                SDL_FreeSurface(surface);
            }
        }
        
        if (gameOver && font) {
            SDL_Surface* surface = TTF_RenderText_Solid(font, "GAME OVER! Press SPACE to restart", TEXT_COLOR);
            if (surface) {
                SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
                SDL_Rect textRect = {
                    SCREEN_WIDTH/2 - surface->w/2,
                    SCREEN_HEIGHT/2 - surface->h/2,
                    surface->w,
                    surface->h
                };
                SDL_RenderCopy(renderer, texture, NULL, &textRect);
                SDL_DestroyTexture(texture);
                SDL_FreeSurface(surface);
            }
        }
        
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    
    // Cleanup
    for (auto layer : layers) {
        if (layer->texture) SDL_DestroyTexture(layer->texture);
        delete layer;
    }
    
    if (playerTexture) SDL_DestroyTexture(playerTexture);
    if (font) TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    
    return 0;
}