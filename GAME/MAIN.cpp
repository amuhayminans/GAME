//24L-0618,24L0963,24L-0514--->BCS 1B

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>
#include <SFML/Network.hpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <sstream>

using namespace sf;
using namespace std;

const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const float BULLET_SPEED = 7.0f;
const float ENEMY_SPEED = 2.0f;
const int MAX_BULLETS = 5;
int lives = 2;
int score = 0;
int level = 1;
bool levelchange = false;
Clock transitionClock;
float playerSpeed = 5.0f;
const float SPEED_DECREASE_FACTOR = 0.8f;
bool gameStarted = false;

// AUDIO
Music backgroundMusic;
SoundBuffer shootBuffer, explosionBuffer, levelUpBuffer;
Sound shootSound, explosionSound, levelUpSound;

struct GameObject 
{
    Sprite shape;
    bool active;
};

Text instructions(const Font & font, const string & content, unsigned int characterSize, const Color & color, float yPosition) 
{
    Text text(content, font, characterSize);
    text.setFillColor(color);
    text.setOrigin(text.getGlobalBounds().width / 2, text.getGlobalBounds().height / 2);
    text.setPosition(SCREEN_WIDTH / 2, yPosition);
    return text;
}

void handlePlayerMovement(GameObject & player) 
{
    if (Keyboard::isKeyPressed(Keyboard::Left) ||Keyboard::isKeyPressed(Keyboard::A)) 
    {
        player.shape.move(-playerSpeed, 0);
    }
    if (Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D)) 
    {
        player.shape.move(playerSpeed, 0);
    }

    Vector2f position = player.shape.getPosition();
    //PLANE RESTRICTION WITHIN SCREEN
    position.x = max(0.0f, min(position.x, SCREEN_WIDTH - player.shape.getGlobalBounds().width));
    player.shape.setPosition(position);
}

void fireBullet(const GameObject & player, vector<GameObject>&bullets, const Texture & bulletTexture) 
{
    if (bullets.size() < MAX_BULLETS) 
    {
        GameObject bullet;
        bullet.shape.setTexture(bulletTexture);
        bullet.shape.setScale(0.30f, 0.30f);
        //BULLETS POSITION AT THE CENTER OF PLANE
        bullet.shape.setPosition(player.shape.getPosition().x + player.shape.getGlobalBounds().width / 2 - bullet.shape.getGlobalBounds().width / 2,player.shape.getPosition().y);
        bullet.active = true;
        bullets.push_back(bullet);
        shootSound.play();
    }
}

void updateBullets(vector<GameObject>&bullets)
{
    for (auto& bullet : bullets) 
    {
        if (bullet.active) 
        {
            bullet.shape.move(0, -BULLET_SPEED);
            //CHECK IF THE BULLET IS OUT OF SCREN
            if (bullet.shape.getPosition().y < 0) 
            {
                bullet.active = false;
            }
        }
    }
    //BUULETS REMOVE
    bullets.erase(remove_if(bullets.begin(), bullets.end(),[](const GameObject& bullet) 
        { 
            return !bullet.active; 
        }),bullets.end());
}

void createEnemies(vector<GameObject>&enemies, const sf::Texture & enemyTexture) 
{
    int rows = 3 + (level - 1);//INCREASE OD ROWS WITH LVLS
    int cols = 5 + (level - 1);//INCREASE OF COLS WITH LVLS
    for (int i = 0; i < rows; i++) 
    {
        for (int j = 0; j < cols; j++) 
        {
            GameObject enemy;
            enemy.shape.setTexture(enemyTexture);
            enemy.shape.setScale(0.3f, 0.3f);
            //CREATE SPACES BETWEEN ENEMIES
            float spacing = (SCREEN_WIDTH - 100) / (cols + 1);
            enemy.shape.setPosition(spacing * (j + 1) - enemy.shape.getGlobalBounds().width / 2,i * (enemy.shape.getGlobalBounds().height + 20) + 50);
            enemy.active = true;
            enemies.push_back(enemy);
        }
    }
}

bool moveEnemies(vector<GameObject>&enemies, int& direction) 
{
    bool changeDirection = false;
    for (auto& enemy : enemies)
    {
        if (enemy.active) 
        {
            enemy.shape.move(direction * ENEMY_SPEED, 0);
            //CHECK ENEMY HITTING BOUNDARY 
            if (enemy.shape.getPosition().x <= 0 || enemy.shape.getPosition().x >= SCREEN_WIDTH - enemy.shape.getGlobalBounds().width) 
            {
                changeDirection = true;
            }
            //IF ENEMY TOUCHES PLANE GAME OVER
            if (enemy.shape.getPosition().y >= SCREEN_HEIGHT - enemy.shape.getGlobalBounds().height) 
            {
                return true;
            }
        }
    }
    if (changeDirection)
    {
        direction = -direction;//CHANGE OF DIRECTION AFTER HITTING BOUNDARY BY ENEMY
        for (auto& enemy : enemies)
        {
            if (enemy.active) 
            {
                enemy.shape.move(0, enemy.shape.getGlobalBounds().height);//AFTER HITING MOVE DOWN ENEMY
            }
        }
    }
    return false;
}

//CHECK COLLISION B/W ENEMY AND BULLET
void checkCollisions(vector<GameObject>&bullets, vector<GameObject>&enemies) 
{
    for (auto& bullet : bullets) 
    {
        if (bullet.active) 
        {
            for (auto& enemy : enemies)
            {
                if (enemy.active && bullet.shape.getGlobalBounds().intersects(enemy.shape.getGlobalBounds())) 
                {
                    bullet.active = false;//FOR REMOVAL OF BULLET
                    enemy.active = false;//FOR REMOVAL OF ROCK
                    score += 10;
                    explosionSound.play();
                    break;
                }
            }
        }
    }
}

//COLLISION B/W PLAYER AND ROCK
bool checkPlayerCollision(const GameObject & player, const vector<GameObject>&enemies)
{
    for (const auto& enemy : enemies) 
    {
        if (enemy.active && player.shape.getGlobalBounds().intersects(enemy.shape.getGlobalBounds())) 
        {
            return true;
        }
    }
    return false;
}

void drawGameObjects(RenderWindow & window, const vector<GameObject>&objects) 
{
    for (const auto& obj : objects) 
    {
        if (obj.active) {
            window.draw(obj.shape);//DRAW SHAPES
        }
    }
}
//DRAW INSTRUCTIONS BEFORE GAME
void displayInstructions(RenderWindow & window, const Font & font)
{
    vector<Text> instructionTexts;
    instructionTexts.push_back(instructions(font, "INSTRUCTIONS:", 30,Color::White, SCREEN_HEIGHT / 2 - 100));
    instructionTexts.push_back(instructions(font, "Use (Left/Right Arrow or A/D) to move", 24, Color::White, SCREEN_HEIGHT / 2 - 50));
    instructionTexts.push_back(instructions(font, "Press Space to fire bullets", 24, Color::White, SCREEN_HEIGHT / 2));
    instructionTexts.push_back(instructions(font, "Avoid hitting space debris", 24, Color::White, SCREEN_HEIGHT / 2 + 50));
    instructionTexts.push_back(instructions(font, "Press SPACE to start the game", 24, Color::White, SCREEN_HEIGHT / 2 + 100));

    window.clear();
    for (const auto& text : instructionTexts)
    {
        window.draw(text);
    }
    window.display();
}

//DRAW SCORES etc AFTER GAME ENDED
void displayGameEndedScreen(RenderWindow & window, const Font & font, int score)
{
    window.clear();

    Text gameOverText = instructions(font, "GAME OVER", 48, Color::Red, SCREEN_HEIGHT / 2 - 100);
    window.draw(gameOverText);

    Text scoreText = instructions(font, "Final Score: " + to_string(score), 36, Color::White, SCREEN_HEIGHT / 2);
    window.draw(scoreText);

    Text restartText = instructions(font, "Press ESC to restart", 24,Color::Yellow, SCREEN_HEIGHT / 2 + 100);
    window.draw(restartText);

    window.display();
}

//FOR MUSIC EFFECTS
void loadAudio() 
{
    if (!backgroundMusic.openFromFile("background_music.mp3")) 
    {
        cout << "Error loading background music!" << endl;
    }
    if (!shootBuffer.loadFromFile("shoot.mp3") ||!explosionBuffer.loadFromFile("explosion.mp3") ||!levelUpBuffer.loadFromFile("level_up.mp3")) 
    {
        cout << "Error loading sound effects!" << endl;
    }

    shootSound.setBuffer(shootBuffer);
    explosionSound.setBuffer(explosionBuffer);
    levelUpSound.setBuffer(levelUpBuffer);

    backgroundMusic.setLoop(true);
    backgroundMusic.setVolume(15);
    explosionSound.setVolume(10);
}

int main() 
{

    RenderWindow window(VideoMode(SCREEN_WIDTH, SCREEN_HEIGHT), "Space Shooter : Galaxy", Style::Titlebar | Style::Resize | Style::Close);
    window.setFramerateLimit(60);

    Texture bgTexture, playerTexture, bulletTexture, enemyTexture;
    Font font;

    if (!bgTexture.loadFromFile("final.png") || !playerTexture.loadFromFile("Untitled design_processed.png") ||!bulletTexture.loadFromFile("bullet_processed_processed.jpg") || !enemyTexture.loadFromFile("Rocks_processed.jpeg") ||!font.loadFromFile("Voltaire-Frangela.ttf"))
    {
        cout << "Error loading resources!" << endl;
        return -1;
    }

    loadAudio();

    Sprite background(bgTexture);
    //SET SIZE ACC TO SCREEN
    background.setScale(static_cast<float>(SCREEN_WIDTH) / bgTexture.getSize().x,static_cast<float>(SCREEN_HEIGHT) / bgTexture.getSize().y);

    //PLAYER SETUP
    GameObject player;
    player.shape.setTexture(playerTexture);
    player.shape.setScale(0.45f, 0.45f);
    player.shape.setPosition(SCREEN_WIDTH / 2 - player.shape.getGlobalBounds().width / 2,SCREEN_HEIGHT - player.shape.getGlobalBounds().height - 20);
    player.active = true;

    //ROCKS ANDBULLETS VECTORS 
    vector<GameObject> bullets;
    vector<GameObject> enemies;
    createEnemies(enemies, enemyTexture);

    int enemyDirection = 1;
    bool gameEnded = false;//FOR GAME ENDED SCREEN
    bool showGameEndedScreen = false;//FOR GAME LOST SCREEN

    backgroundMusic.play();

    while (window.isOpen())
    {
        Event event;
        while (window.pollEvent(event)) 
        {
            if (event.type == Event::Closed) 
            {
                window.close();
            }
            if (event.type == Event::KeyPressed)
            {
                if (event.key.code == Keyboard::Space) 
                {
                    if (!gameStarted)
                    {
                        gameStarted = true;
                    }
                    else if (!gameEnded) {
                        fireBullet(player, bullets, bulletTexture);
                    }
                }
                if (event.key.code == Keyboard::Escape) 
                {
                    if (showGameEndedScreen || (gameEnded && lives == 0))
                    {
                        // Restart the game from level one
                        score = 0;
                        lives = 2;
                        level = 1;
                        playerSpeed = 5.0f;
                        bullets.clear();
                        enemies.clear();
                        createEnemies(enemies, enemyTexture);
                        gameEnded = false;
                        showGameEndedScreen = false;
                    }
                    else if (gameEnded && lives > 0) {
                        bullets.clear();
                        enemies.clear();
                        createEnemies(enemies, enemyTexture);
                        gameEnded = false;
                        lives--;
                    }
                }
            }
        }

        //DISPLAY INSTRUCTIONS
        if (!gameStarted) 
        {
            displayInstructions(window, font);
            continue;
        }
        //DISPLAY GAME OVER SCREEN
        if (showGameEndedScreen)
        {
            displayGameEndedScreen(window, font, score);
            continue;
        }

        //PLAYER AND ENEMY COLLIDEs
        if (checkPlayerCollision(player, enemies))
        {
            lives--;
            explosionSound.play(); // Play explosion sound when player collides
            if (lives > 0) {
                enemies.clear();
                bullets.clear();
                createEnemies(enemies, enemyTexture);
            }
            else
            {
                gameEnded = true;
                showGameEndedScreen = true;
            }
        }

        if (levelchange) 
        {
            window.clear();
            window.draw(background);
            Text transitionText = instructions(font, "Level " + to_string(level), 48, sf::Color::Yellow, SCREEN_HEIGHT / 2);
            window.draw(transitionText);
            window.display();

            //FOR 3s LEVEL IS SHOWN
            if (transitionClock.getElapsedTime().asSeconds() >= 3.0f) 
            {
                levelchange = false;
                enemies.clear();
                bullets.clear();
                createEnemies(enemies, enemyTexture);
                playerSpeed *= SPEED_DECREASE_FACTOR;
                
            }
            continue;
        }
        //ALL ENEMY DESTROY NEXT LVL START OTHERWISE END
        else if (!gameEnded) 
        {
            handlePlayerMovement(player);
            updateBullets(bullets);
            checkCollisions(bullets, enemies);
            if (moveEnemies(enemies, enemyDirection) || count_if(enemies.begin(), enemies.end(), [](const GameObject& e) { return e.active; }) == 0) //CHECK IF ALL THE ENEMIES FINISH
            {
                if (lives > 0) {
                    levelUpSound.play();
                    level++;
                    levelchange = true;
                    transitionClock.restart();
                }
                else {
                    gameEnded = true;
                    showGameEndedScreen = true;
                }
            }
        }
        
        //RENDERING OF GAME LIKE DISPLAY SCORES HEALTH LEVEL
        if (!showGameEndedScreen) 
        {
            window.clear();
            window.draw(background);
            drawGameObjects(window, bullets);
            drawGameObjects(window, enemies);
            window.draw(player.shape);

            Text scoreText = instructions(font, "SCORE: " + to_string(score), 24, sf::Color::White, 20);
            scoreText.setOrigin(scoreText.getGlobalBounds().width, 0);
            scoreText.setPosition(SCREEN_WIDTH - 10, 10);
            window.draw(scoreText);

            Text livesText = instructions(font, "LIVES: " + to_string(lives), 24, sf::Color::White, 50);
            livesText.setOrigin(livesText.getGlobalBounds().width, 0);
            livesText.setPosition(SCREEN_WIDTH - 10, 40);
            window.draw(livesText);

            Text levelText = instructions(font, "LEVEL: " + to_string(level), 24, sf::Color::White, 20);
            levelText.setOrigin(0, levelText.getGlobalBounds().height / 2);
            levelText.setPosition(10, 20);
            window.draw(levelText);

            window.display();
        }
    }
    return 0;
}
