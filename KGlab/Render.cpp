#include "Render.h"
#include "GUItextRectangle.h"
#include "MyShaders.h"
#include "ObjLoader.h"
#include "Texture.h"

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <iomanip>
#include <iostream>
#include <sstream>

#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>

#include <algorithm>


#include "debout.h"

// Внутренняя логика "движка"
#include "MyOGL.h"
extern OpenGL gl;
#include "Light.h"
Light light;
#include "Camera.h"
Camera camera;

bool texturing = true;
bool lightning = true;
bool alpha = false;

struct Laser
{
    double x;
    double y;
    double z;
    bool active;
};

struct Asteroid
{
    double x;
    double y;
    double z;

    double radius;
    double speed;
    bool active;

    double rotX;
    double rotY;
    double rotZ;
    double rotSpeed;
};

struct ShieldPowerUp
{
    double x;
    double y;
    double z;

    double speed;
    double rot;
    bool active;
};

struct Particle
{
    double x;
    double y;
    double z;

    double vx;
    double vy;
    double vz;

    double life;
    double maxLife;

    float r;
    float g;
    float b;

    bool active;
};

struct AmmoPowerUp
{
    double x;
    double y;
    double z;

    double speed;
    double rot;
    bool active;
};

double playerX = 0.0;
double playerY = 0.0;
double playerZ = 0.0;

double followCamX = 0.0;
double followCamY = 0.0;

double fieldHalfWidth = 4.0;
double fieldHalfHeight = 2.4;

int score = 0;
int bestScore = 0;
int hp = 3;
bool gameOver = false;
bool gameStarted = false;

bool gamePaused = false;
bool pWasPressed = false;

double gameTime = 0.0;
double difficulty = 1.0;
int level = 1;

bool playerInvulnerable = false;
double invulnerableTimer = 0.0;
double invulnerableDuration = 1.0;

bool shieldActive = false;
double shieldTimer = 0.0;
double shieldDuration = 6.0;

double shieldSpawnTimer = 8.0;

double shootCooldown = 0.0;
double asteroidSpawnTimer = 0.0;

const int maxAmmo = 5;
int currentAmmo = maxAmmo;

bool reloading = false;
double reloadTimer = 0.0;
double reloadDuration = 1.5;

bool infiniteAmmoActive = false;
double infiniteAmmoTimer = 0.0;
double infiniteAmmoDuration = 6.0;

double ammoPowerUpSpawnTimer = 12.0;



std::vector<Laser> lasers;
std::vector<Asteroid> asteroids;
std::vector<Particle> particles;
std::vector<ShieldPowerUp> shieldPowerUps;
std::vector<AmmoPowerUp> ammoPowerUps;

ObjModel shipModel;
bool shipModelLoaded = false;

ObjModel asteroidModel;
bool asteroidModelLoaded = false;


// Умножение матриц c[M1][N1] = a[M1][N1] * b[M2][N2]
template <typename T, int M1, int N1, int M2, int N2> void MatrixMultiply(const T* a, const T* b, T* c)
{
    for (int i = 0; i < M1; ++i)
    {
        for (int j = 0; j < N2; ++j)
        {
            c[i * N2 + j] = T(0);
            for (int k = 0; k < N1; ++k)
            {
                c[i * N2 + j] += a[i * N1 + k] * b[k * N2 + j];
            }
        }
    }
}

// Текстовый прямоугольник в верхнем правом углу.
GuiTextRectangle text;
GuiTextRectangle centerText;
GuiTextRectangle gameOverText;


Shader emissive_sh;
bool emissiveShaderLoaded = false;

Shader object_texture_sh;
bool objectTextureShaderLoaded = false;

//Texture stankin_tex, vb_tex, monkey_tex;
Texture asteroid_tex;
Texture ship_tex;

double randomRange(double minValue, double maxValue)
{
    double t = rand() / static_cast<double>(RAND_MAX);
    return minValue + t * (maxValue - minValue);
}

double distance3D(double x1, double y1, double z1, double x2, double y2, double z2)
{
    double dx = x1 - x2;
    double dy = y1 - y2;
    double dz = z1 - z2;

    return sqrt(dx * dx + dy * dy + dz * dz);
}

void resetGame()
{
    playerX = 0.0;
    playerY = 0.0;
    playerZ = 0.0;

    score = 0;
    hp = 3;
    gameOver = false;
    gameStarted = false;
    gamePaused = false;
    pWasPressed = false;

    gameTime = 0.0;
    difficulty = 1.0;
    level = 1;

    lasers.clear();
    asteroids.clear();
    particles.clear();

    shootCooldown = 0.0;
    asteroidSpawnTimer = 0.0;

    currentAmmo = maxAmmo;
    reloading = false;
    reloadTimer = 0.0;

    playerInvulnerable = false;
    invulnerableTimer = 0.0;

    shieldPowerUps.clear();

    shieldActive = false;
    shieldTimer = 0.0;
    shieldSpawnTimer = 8.0;

    ammoPowerUps.clear();

    infiniteAmmoActive = false;
    infiniteAmmoTimer = 0.0;
    ammoPowerUpSpawnTimer = 12.0;
}



void updateGameFieldSize();
void spawnAsteroid()
{

    updateGameFieldSize();

    Asteroid a;
    a.x = randomRange(-fieldHalfWidth, fieldHalfWidth);
    a.y = randomRange(-fieldHalfHeight, fieldHalfHeight);
    a.z = -22.0;
    a.radius = randomRange(0.18, 0.35 + 0.04 * difficulty);
    a.speed = randomRange(2.0, 4.0) * difficulty;
    a.active = true;

    a.rotX = randomRange(0.0, 360.0);
    a.rotY = randomRange(0.0, 360.0);
    a.rotZ = randomRange(0.0, 360.0);
    a.rotSpeed = randomRange(40.0, 120.0);

    asteroids.push_back(a);
}


void spawnShieldPowerUp()
{
    updateGameFieldSize();

    ShieldPowerUp s;

    s.x = randomRange(-fieldHalfWidth * 0.8, fieldHalfWidth * 0.8);
    s.y = randomRange(-fieldHalfHeight * 0.8, fieldHalfHeight * 0.8);
    s.z = -22.0;

    s.speed = randomRange(2.0, 3.2);
    s.rot = 0.0;
    s.active = true;

    shieldPowerUps.push_back(s);
}

void spawnAmmoPowerUp()
{
    updateGameFieldSize();

    AmmoPowerUp a;

    a.x = randomRange(-fieldHalfWidth * 0.8, fieldHalfWidth * 0.8);
    a.y = randomRange(-fieldHalfHeight * 0.8, fieldHalfHeight * 0.8);
    a.z = -22.0;

    a.speed = randomRange(2.0, 3.2);
    a.rot = 0.0;
    a.active = true;

    ammoPowerUps.push_back(a);
}

void initRender()
{
    //// Настройка шейдеров
    //cassini_sh.VshaderFileName = "shaders/v.vert";
    //cassini_sh.FshaderFileName = "shaders/cassini.frag";
    //cassini_sh.LoadShaderFromFile();
    //cassini_sh.Compile();

    //phong_sh.VshaderFileName = "shaders/v.vert";
    //phong_sh.FshaderFileName = "shaders/light.frag";
    //phong_sh.LoadShaderFromFile();
    //phong_sh.Compile();

    //vb_sh.VshaderFileName = "shaders/v.vert";
    //vb_sh.FshaderFileName = "shaders/vb.frag";
    //vb_sh.LoadShaderFromFile();
    //vb_sh.Compile();

    //simple_texture_sh.VshaderFileName = "shaders/v.vert";
    //simple_texture_sh.FshaderFileName = "shaders/textureShader.frag";
    //simple_texture_sh.LoadShaderFromFile();
    //simple_texture_sh.Compile();

    //stankin_tex.LoadTexture("textures/stankin.png");
    //vb_tex.LoadTexture("textures/vb.png");
    //monkey_tex.LoadTexture("textures/monkey.png");

    emissive_sh.VshaderFileName = "shaders/emissive.vert";
    emissive_sh.FshaderFileName = "shaders/emissive.frag";
    emissive_sh.LoadShaderFromFile();
    emissive_sh.Compile();

    object_texture_sh.VshaderFileName = "shaders/object_texture.vert";
    object_texture_sh.FshaderFileName = "shaders/object_texture.frag";
    object_texture_sh.LoadShaderFromFile();
    object_texture_sh.Compile();

    objectTextureShaderLoaded = true;

    emissiveShaderLoaded = true;

    shipModel.LoadModel("models/space_hunter_ship_uv.obj");
    shipModelLoaded = true;
    asteroidModel.LoadModel("models/space_hunter_asteroid_closed_uv.obj");
    asteroidModelLoaded = true;

    //==============НАСТРОЙКА ТЕКСТУР================
    // 4 байта на хранение пикселя
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);


    asteroid_tex.LoadTexture("textures/asteroid.png");
    ship_tex.LoadTexture("textures/ship.png");

    //================НАСТРОЙКА КАМЕРЫ======================
    camera.caclulateCameraPos();

    // привязываем камеру к событиям "движка"
    gl.WheelEvent.reaction(&camera, &Camera::Zoom);
    gl.MouseMovieEvent.reaction(&camera, &Camera::MouseMovie);
    gl.MouseLeaveEvent.reaction(&camera, &Camera::MouseLeave);
    gl.MouseLdownEvent.reaction(&camera, &Camera::MouseStartDrag);
    gl.MouseLupEvent.reaction(&camera, &Camera::MouseStopDrag);
    //==============НАСТРОЙКА СВЕТА===========================
    // Привязываем свет к событиям "движка"
    gl.MouseMovieEvent.reaction(&light, &Light::MoveLight);
    gl.KeyDownEvent.reaction(&light, &Light::StartDrug);
    gl.KeyUpEvent.reaction(&light, &Light::StopDrug);
    //========================================================
    //====================Прочее==============================
    //gl.KeyDownEvent.reaction(switchModes);
    text.setSize(1000, 380);
    centerText.setSize(800, 360);
    gameOverText.setSize(800, 260);
    //========================================================

    camera.setPosition(0, 0, 6);

    glClearColor(0.005f, 0.005f, 0.025f, 1.0f);
}

float view_matrix[16];
double full_time = 0;
int location = 0;

void spawnExplosion(double x, double y, double z, int count)
{
    for (int i = 0; i < count; i++)
    {
        Particle p;

        p.x = x;
        p.y = y;
        p.z = z;

        p.vx = randomRange(-1.5, 1.5);
        p.vy = randomRange(-1.5, 1.5);
        p.vz = randomRange(-1.5, 1.5);

        p.life = randomRange(0.4, 0.8);
        p.maxLife = p.life;

        // Цвета взрыва: оранжево-жёлтые
        p.r = static_cast<float>(randomRange(0.8, 1.0));
        p.g = static_cast<float>(randomRange(0.25, 0.7));
        p.b = static_cast<float>(randomRange(0.0, 0.1));

        p.active = true;

        particles.push_back(p);
    }
}

void updateGameFieldSize()
{
    double width = static_cast<double>(gl.getWidth());
    double height = static_cast<double>(gl.getHeight());

    if (height <= 0.0)
        height = 1.0;

    double aspect = width / height;

    double fovDegrees = 72.0;
    double fovRadians = fovDegrees * 3.1415926535 / 180.0;

    // Камера на z = 6.5, корабль на z = 0
    double cameraZ = 6.5;
    double playerPlaneZ = 0.0;
    double distanceToPlayerPlane = cameraZ - playerPlaneZ;

    // Видимая половина высоты на плоскости корабля
    fieldHalfHeight = tan(fovRadians * 0.5) * distanceToPlayerPlane;

    // Видимая половина ширины с учётом пропорций окна
    fieldHalfWidth = fieldHalfHeight * aspect;

    // Небольшой запас, чтобы корабль не уходил прямо в край экрана
    fieldHalfWidth *= 0.90;
    fieldHalfHeight *= 0.85;
}

void updateDifficulty(double delta_time)
{
    gameTime += delta_time;

    // Каждые примерно 20 секунд сложность растёт
    difficulty = 1.0 + gameTime / 25.0;

    // Ограничим, чтобы игра не становилась невозможной слишком быстро
    if (difficulty > 5.0)
        difficulty = 5.0;

    level = static_cast<int>(difficulty);

    if (level < 1)
        level = 1;
}

void updateGame(double delta_time)
{
    if (gl.isKeyPressed('R'))
    {
        resetGame();
    }

    if (!gameStarted)
    {
        if (gl.isKeyPressed(VK_RETURN))
        {
            gameStarted = true;
        }

        return;
    }

    if (gameOver)
    {
        return;
    }

    bool pNow = gl.isKeyPressed('P');

    if (pNow && !pWasPressed)
    {
        gamePaused = !gamePaused;
    }

    pWasPressed = pNow;

    if (gamePaused)
    {
        return;
    }

    if (playerInvulnerable)
    {
        invulnerableTimer -= delta_time;

        if (invulnerableTimer <= 0.0)
        {
            playerInvulnerable = false;
            invulnerableTimer = 0.0;
        }
    }

    if (shieldActive)
    {
        shieldTimer -= delta_time;

        if (shieldTimer <= 0.0)
        {
            shieldActive = false;
            shieldTimer = 0.0;
        }
    }

    if (shootCooldown > 0)
    {
        shootCooldown -= delta_time;
    }

    if (reloading)
    {
        reloadTimer -= delta_time;

        if (reloadTimer <= 0.0)
        {
            reloading = false;
            currentAmmo = maxAmmo;
            reloadTimer = 0.0;
        }
    }

    if (infiniteAmmoActive)
    {
        infiniteAmmoTimer -= delta_time;

        if (infiniteAmmoTimer <= 0.0)
        {
            infiniteAmmoActive = false;
            infiniteAmmoTimer = 0.0;

            currentAmmo = maxAmmo;
            reloading = false;
            reloadTimer = 0.0;
        }
    }

    updateGameFieldSize();
    updateDifficulty(delta_time);

    double moveSpeed = 3.0;

    if (gl.isKeyPressed('A'))
        playerX -= moveSpeed * delta_time;

    if (gl.isKeyPressed('D'))
        playerX += moveSpeed * delta_time;

    if (gl.isKeyPressed('W'))
        playerY += moveSpeed * delta_time;

    if (gl.isKeyPressed('S'))
        playerY -= moveSpeed * delta_time;

    if (playerX < -fieldHalfWidth) playerX = -fieldHalfWidth;
    if (playerX > fieldHalfWidth) playerX = fieldHalfWidth;

    if (playerY < -fieldHalfHeight) playerY = -fieldHalfHeight;
    if (playerY > fieldHalfHeight) playerY = fieldHalfHeight;


    if (gl.isKeyPressed(VK_SPACE) && shootCooldown <= 0 && (!reloading || infiniteAmmoActive))
    {
        if (currentAmmo > 0 || infiniteAmmoActive)
        {
            Laser l;
            l.x = playerX;
            l.y = playerY;
            l.z = playerZ - 0.4;
            l.active = true;

            lasers.push_back(l);

            shootCooldown = 0.22;

            if (!infiniteAmmoActive)
            {
                currentAmmo--;

                if (currentAmmo <= 0)
                {
                    reloading = true;
                    reloadTimer = reloadDuration;
                }
            }
        }
    }

    for (auto& l : lasers)
    {
        if (!l.active)
            continue;

        l.z -= 13.0 * delta_time;

        if (l.z < -22.0)
            l.active = false;
    }

    asteroidSpawnTimer -= delta_time;

    if (asteroidSpawnTimer <= 0.0)
    {
        spawnAsteroid();
        double minSpawn = 0.25;
        double maxSpawn = 1.1 / difficulty;

        if (maxSpawn < minSpawn)
            maxSpawn = minSpawn;

        asteroidSpawnTimer = randomRange(minSpawn, maxSpawn);
    }

    shieldSpawnTimer -= delta_time;

    if (shieldSpawnTimer <= 0.0)
    {
        spawnShieldPowerUp();

        // Следующий щит появится случайно через 10–18 секунд
        shieldSpawnTimer = randomRange(10.0, 18.0);
    }

    ammoPowerUpSpawnTimer -= delta_time;

    if (ammoPowerUpSpawnTimer <= 0.0)
    {
        spawnAmmoPowerUp();

        // Следующий бонус патронов появится через 14–22 секунды
        ammoPowerUpSpawnTimer = randomRange(14.0, 22.0);
    }

    for (auto& a : asteroids)
    {
        if (!a.active)
            continue;

        a.z += a.speed * delta_time;

        a.rotX += a.rotSpeed * delta_time;
        a.rotY += a.rotSpeed * 0.7 * delta_time;
        a.rotZ += a.rotSpeed * 0.4 * delta_time;

        if (a.z > 3.0)
        {
            a.active = false;
        }
    }

    for (auto& s : shieldPowerUps)
    {
        if (!s.active)
            continue;

        s.z += s.speed * delta_time;
        s.rot += 120.0 * delta_time;

        if (s.z > 3.0)
        {
            s.active = false;
            continue;
        }

        if (abs(s.z - playerZ) < 0.45)
        {
            double dx = playerX - s.x;
            double dy = playerY - s.y;

            double distanceXY = sqrt(dx * dx + dy * dy);

            if (distanceXY < 0.55)
            {
                s.active = false;

                shieldActive = true;
                shieldTimer = shieldDuration;

                spawnExplosion(playerX, playerY, playerZ, 20);
            }
        }
    }

    for (auto& a : ammoPowerUps)
    {
        if (!a.active)
            continue;

        a.z += a.speed * delta_time;
        a.rot += 150.0 * delta_time;

        if (a.z > 3.0)
        {
            a.active = false;
            continue;
        }

        if (abs(a.z - playerZ) < 0.45)
        {
            double dx = playerX - a.x;
            double dy = playerY - a.y;

            double distanceXY = sqrt(dx * dx + dy * dy);

            if (distanceXY < 0.55)
            {
                a.active = false;

                infiniteAmmoActive = true;
                infiniteAmmoTimer = infiniteAmmoDuration;

                reloading = false;
                reloadTimer = 0.0;
                currentAmmo = maxAmmo;

                spawnExplosion(playerX, playerY, playerZ, 20);
            }
        }
    }

    for (auto& l : lasers)
    {
        if (!l.active)
            continue;

        for (auto& a : asteroids)
        {
            if (!a.active)
                continue;

            double dx = l.x - a.x;
            double dy = l.y - a.y;
            double distanceXY = sqrt(dx * dx + dy * dy);

            // Лазер рисуется как отрезок по Z от l.z до l.z - 0.6
            bool zHit = (a.z <= l.z + 0.2 && a.z >= l.z - 1.2);

            if (zHit && distanceXY < a.radius + 0.18)
            {
                spawnExplosion(a.x, a.y, a.z, 25);

                l.active = false;
                a.active = false;
                score += 10;
                if (score > bestScore)
                {
                    bestScore = score;
                }
                break;
            }
        }
    }

    for (auto& a : asteroids)
    {
        if (!a.active)
            continue;

        // Столкновение проверяем только когда астероид рядом с кораблём по Z
        if (abs(a.z - playerZ) < 0.35)
        {
            double dx = playerX - a.x;
            double dy = playerY - a.y;

            double distanceXY = sqrt(dx * dx + dy * dy);

            if (distanceXY < a.radius + 0.25)
            {
                if (shieldActive)
                {
                    spawnExplosion(a.x, a.y, a.z, 25);
                    a.active = false;
                    continue;
                }

                if (!playerInvulnerable)
                {
                    spawnExplosion(playerX, playerY, playerZ, 35);

                    a.active = false;
                    hp--;

                    playerInvulnerable = true;
                    invulnerableTimer = invulnerableDuration;

                    if (hp <= 0)
                    {
                        gameOver = true;
                    }
                }
            }
        }
    }

    for (auto& p : particles)
    {
        if (!p.active)
            continue;

        p.x += p.vx * delta_time;
        p.y += p.vy * delta_time;
        p.z += p.vz * delta_time;

        p.life -= delta_time;

        if (p.life <= 0.0)
        {
            p.active = false;
        }
    }

    lasers.erase(
        std::remove_if(lasers.begin(), lasers.end(),
            [](const Laser& l)
            {
                return !l.active;
            }),
        lasers.end()
    );

    asteroids.erase(
        std::remove_if(asteroids.begin(), asteroids.end(),
            [](const Asteroid& a)
            {
                return !a.active;
            }),
        asteroids.end()
    );
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p)
            {
                return !p.active;
            }),
        particles.end()
    );
    shieldPowerUps.erase(
        std::remove_if(shieldPowerUps.begin(), shieldPowerUps.end(),
            [](const ShieldPowerUp& s)
            {
                return !s.active;
            }),
        shieldPowerUps.end()
    );

    ammoPowerUps.erase(
        std::remove_if(ammoPowerUps.begin(), ammoPowerUps.end(),
            [](const AmmoPowerUp& a)
            {
                return !a.active;
            }),
        ammoPowerUps.end()
    );
}

void drawPlayerShip()
{

    if (playerInvulnerable)
    {
     int blink = static_cast<int>(full_time * 12.0);

       if (blink % 2 == 0)
        {
         return;
        }
    }

    glPushMatrix();

    glTranslated(playerX, playerY, playerZ);

    double roll = 0.0;
    double pitch = 0.0;

    if (gl.isKeyPressed('A'))
        roll = 18.0;

    if (gl.isKeyPressed('D'))
        roll = -18.0;

    if (gl.isKeyPressed('W'))
        pitch = -10.0;

    if (gl.isKeyPressed('S'))
        pitch = 10.0;

    // Наклон корабля при движении
    glRotated(roll, 0, 0, 1);
    glRotated(pitch, 1, 0, 0);

    // Размер модели
    glScaled(1.0, 1.0, 1.0);

    // Материал корабля
    GLfloat shipAmbient[] = { 0.20f, 0.20f, 0.25f, 1.0f };
    GLfloat shipDiffuse[] = { 0.85f, 0.85f, 0.90f, 1.0f };
    GLfloat shipSpecular[] = { 0.80f, 0.90f, 1.00f, 1.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, shipAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, shipDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, shipSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Белый цвет, чтобы текстура не перекрашивалась слишком сильно
    glColor3f(1.0f, 1.0f, 1.0f);

    glEnable(GL_TEXTURE_2D);
    ship_tex.Bind();

    if (objectTextureShaderLoaded)
    {
        object_texture_sh.UseShader();

        // Текстура корабля = texture unit 0
        int locTex = glGetUniformLocationARB(object_texture_sh.program, "tex");
        glUniform1iARB(locTex, 0);

        // Позиция света в видовых координатах
        float light_pos[4] = { light.x(), light.y(), light.z(), 1.0f };
        float light_pos_v[4];

        MatrixMultiply<float, 1, 4, 4, 4>(light_pos, view_matrix, light_pos_v);

        int locLight = glGetUniformLocationARB(object_texture_sh.program, "lightPosView");
        glUniform3fARB(locLight, light_pos_v[0], light_pos_v[1], light_pos_v[2]);

        int locAmbient = glGetUniformLocationARB(object_texture_sh.program, "ambientPower");
        glUniform1fARB(locAmbient, 0.35f);

        int locSpec = glGetUniformLocationARB(object_texture_sh.program, "specPower");
        glUniform1fARB(locSpec, 0.45f);
    }

    if (shipModelLoaded)
    {
        shipModel.Draw();
    }

    if (objectTextureShaderLoaded)
    {
        Shader::DontUseShaders();
    }

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_COLOR_MATERIAL);

    // ПЛАМЯ ДВИГАТЕЛЯ

    glPushMatrix();



    glTranslated(0.0, -0.05, 0.45);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    double flameScale = 1.0 + 0.25 * sin(full_time * 18.0);

    glColor3f(1.0f, 0.35f, 0.05f);

    glBegin(GL_TRIANGLES);

    glVertex3d(-0.08, 0.00, 0.0);
    glVertex3d(0.08, 0.00, 0.0);
    glVertex3d(0.0, -0.22 * flameScale, 0.25);

    glColor3f(1.0f, 0.85f, 0.1f);

    glVertex3d(-0.04, 0.00, 0.01);
    glVertex3d(0.04, 0.00, 0.01);
    glVertex3d(0.0, -0.14 * flameScale, 0.18);

    glEnd();

    if (lightning)
        glEnable(GL_LIGHTING);

    glPopMatrix();

    glPopMatrix();
}

void drawLaser(const Laser& l)
{
    if (!l.active)
        return;

    glPushMatrix();

    glTranslated(l.x, l.y, l.z);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (emissiveShaderLoaded)
    {
        emissive_sh.UseShader();

        int locTime = glGetUniformLocationARB(emissive_sh.program, "Time");
        glUniform1fARB(locTime, static_cast<float>(full_time));

        int locIntensity = glGetUniformLocationARB(emissive_sh.program, "Intensity");
        glUniform1fARB(locIntensity, 2.4f);
    }

    GLUquadric* q = gluNewQuadric();
    gluQuadricNormals(q, GLU_SMOOTH);

    // Лазер летит вдоль -Z.
    // gluCylinder рисует цилиндр вдоль +Z,
    // поэтому переносим начало назад и рисуем вперёд.
    double length = 0.9;

    // ВНЕШНЕЕ ПРОЗРАЧНОЕ СВЕЧЕНИЕ
    glPushMatrix();
    glTranslated(0.0, 0.0, -length);

    glColor4f(1.0f, 0.15f, 0.02f, 0.22f);
    gluCylinder(q, 0.09, 0.09, length, 24, 1);

    glPopMatrix();

    // СРЕДНЯЯ ОБОЛОЧКА
    glPushMatrix();
    glTranslated(0.0, 0.0, -length);

    glColor4f(1.0f, 0.35f, 0.05f, 0.55f);
    gluCylinder(q, 0.055, 0.055, length, 24, 1);

    glPopMatrix();

    // ЯРКОЕ ЯДРО
    glPushMatrix();
    glTranslated(0.0, 0.0, -length);

    glColor4f(1.0f, 0.95f, 0.35f, 1.0f);
    gluCylinder(q, 0.025, 0.025, length, 24, 1);

    // передняя крышка
    glPushMatrix();
    glTranslated(0.0, 0.0, 0.0);
    gluDisk(q, 0.0, 0.025, 24, 1);
    glPopMatrix();

    // задняя крышка
    glPushMatrix();
    glTranslated(0.0, 0.0, length);
    gluDisk(q, 0.0, 0.025, 24, 1);
    glPopMatrix();

    glPopMatrix();

    gluDeleteQuadric(q);

    if (emissiveShaderLoaded)
    {
        Shader::DontUseShaders();
    }

    glDisable(GL_BLEND);

    if (lightning)
        glEnable(GL_LIGHTING);

    glPopMatrix();
}

void drawAsteroid(const Asteroid& a)
{
    if (!a.active)
        return;

    glPushMatrix();

    glTranslated(a.x, a.y, a.z);

    glRotated(a.rotX, 1, 0, 0);
    glRotated(a.rotY, 0, 1, 0);
    glRotated(a.rotZ, 0, 0, 1);

    glScaled(a.radius, a.radius, a.radius);

    GLfloat asteroidAmbient[] = { 0.30f, 0.24f, 0.16f, 1.0f };
    GLfloat asteroidDiffuse[] = { 0.65f, 0.52f, 0.34f, 1.0f };
    GLfloat asteroidSpecular[] = { 0.08f, 0.08f, 0.08f, 1.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, asteroidAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, asteroidDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, asteroidSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 8.0f);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glColor3f(1.0f, 1.0f, 1.0f);

    glEnable(GL_TEXTURE_2D);
    asteroid_tex.Bind();

    if (objectTextureShaderLoaded)
    {
        object_texture_sh.UseShader();

        int locTex = glGetUniformLocationARB(object_texture_sh.program, "tex");
        glUniform1iARB(locTex, 0);

        float light_pos[4] = { light.x(), light.y(), light.z(), 1.0f };
        float light_pos_v[4];

        MatrixMultiply<float, 1, 4, 4, 4>(light_pos, view_matrix, light_pos_v);

        int locLight = glGetUniformLocationARB(object_texture_sh.program, "lightPosView");
        glUniform3fARB(locLight, light_pos_v[0], light_pos_v[1], light_pos_v[2]);

        int locAmbient = glGetUniformLocationARB(object_texture_sh.program, "ambientPower");
        glUniform1fARB(locAmbient, 0.45f);

        int locSpec = glGetUniformLocationARB(object_texture_sh.program, "specPower");
        glUniform1fARB(locSpec, 0.12f);
    }

    if (asteroidModelLoaded)
    {
        asteroidModel.Draw();
    }

    if (objectTextureShaderLoaded)
    {
        Shader::DontUseShaders();
    }

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_COLOR_MATERIAL);

    glPopMatrix();
}

void drawStars()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    double width = static_cast<double>(gl.getWidth());
    double height = static_cast<double>(gl.getHeight());

    if (height <= 0.0)
        height = 1.0;

    double aspect = width / height;

    double starHalfHeight = 7.0;
    double starHalfWidth = starHalfHeight * aspect;

    // ОБЫЧНЫЕ ДАЛЬНИЕ ЗВЁЗДЫ

    glPointSize(2.0f);
    glBegin(GL_POINTS);

    for (int i = 0; i < 350; i++)
    {
        double rx = sin(i * 12.9898) * 43758.5453;
        double ry = sin(i * 78.233) * 24634.6345;
        double rz = sin(i * 37.719) * 13579.2468;

        rx = rx - floor(rx);
        ry = ry - floor(ry);
        rz = rz - floor(rz);

        double x = -starHalfWidth + rx * starHalfWidth * 2.0;
        double y = -starHalfHeight + ry * starHalfHeight * 2.0;
        double z = -6.0 - rz * 40.0;

        float brightness = 0.45f + 0.55f * static_cast<float>(fabs(sin(i * 17.13)));

        glColor3f(brightness, brightness, brightness);
        glVertex3d(x, y, z);
    }

    glEnd();

    // ЗВЁЗДНЫЕ СЛЕДЫ ДЛЯ ЭФФЕКТА СКОРОСТИ

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(1.5f);
    glBegin(GL_LINES);

    for (int i = 0; i < 90; i++)
    {
        double rx = sin(i * 31.17) * 72831.123;
        double ry = sin(i * 91.71) * 51937.531;
        double rz = sin(i * 44.33) * 19377.777;

        rx = rx - floor(rx);
        ry = ry - floor(ry);
        rz = rz - floor(rz);

        double x = -starHalfWidth + rx * starHalfWidth * 2.0;
        double y = -starHalfHeight + ry * starHalfHeight * 2.0;

        // Двигаем следы по Z во времени
        double z = -5.0 - fmod(rz * 35.0 + full_time * 8.0, 35.0);

        double length = 0.45 + 0.35 * fabs(sin(i * 9.21));

        float alpha = 0.25f + 0.35f * static_cast<float>(fabs(sin(i * 5.37)));

        glColor4f(0.75f, 0.90f, 1.0f, alpha);
        glVertex3d(x, y, z);

        glColor4f(0.75f, 0.90f, 1.0f, 0.0f);
        glVertex3d(x, y, z + length);
    }

    glEnd();

    glLineWidth(1.0f);
    glDisable(GL_BLEND);

    glPointSize(1.0f);

    if (lightning)
        glEnable(GL_LIGHTING);
}

void setupSpaceCamera(double delta_time)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    double width = static_cast<double>(gl.getWidth());
    double height = static_cast<double>(gl.getHeight());

    if (height <= 0.0)
        height = 1.0;

    double aspect = width / height;

    gluPerspective(72.0, aspect, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Камера плавно догоняет корабль.
    double cameraSmooth = 4.0;

    followCamX += (playerX - followCamX) * delta_time * cameraSmooth;
    followCamY += (playerY - followCamY) * delta_time * cameraSmooth;

    // Камера находится позади корабля, но смещается вместе с ним.
    gluLookAt(
        followCamX, followCamY + 0.35, 6.5,      // позиция камеры
        followCamX, followCamY, -8.0,            // куда смотрит камера
        0.0, 1.0, 0.0
    );
}

void drawParticles()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPointSize(5.0f);

    glBegin(GL_POINTS);

    for (const auto& p : particles)
    {
        if (!p.active)
            continue;

        float alpha = static_cast<float>(p.life / p.maxLife);

        glColor4f(p.r, p.g, p.b, alpha);
        glVertex3d(p.x, p.y, p.z);
    }

    glEnd();

    glPointSize(1.0f);

    glDisable(GL_BLEND);

    if (lightning)
        glEnable(GL_LIGHTING);
}

void drawStartScreen()
{
    if (gameStarted)
        return;

    std::wstringstream ss;

    ss << L"SPACE HUNTER\n"
        << L"\n"
        << L"Asteroid Attack\n"
        << L"\n"
        << L"Press ENTER to start\n"
        << L"\n"
        << L"WASD - move\n"
        << L"SPACE - shoot\n"
        << L"R - restart\n";

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    int blockWidth = 800;
    int blockHeight = 360;

    int x = gl.getWidth() / 2 - blockWidth / 2;
    int y = gl.getHeight() / 2 - blockHeight / 2;

    centerText.setPosition(x, y);
    centerText.setText(ss.str().c_str());
    centerText.Draw();

    glEnable(GL_DEPTH_TEST);

    if (lightning)
    {
        glEnable(GL_LIGHTING);
    }
}

void drawPauseScreen()
{
    if (!gamePaused || !gameStarted || gameOver)
        return;

    std::wstringstream ss;

    ss << L"PAUSED\n"
        << L"\n"
        << L"Press P to continue\n";

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    int blockWidth = 800;
    int blockHeight = 220;

    int x = gl.getWidth() / 2 - blockWidth / 2;
    int y = gl.getHeight() / 2 - blockHeight / 2;

    centerText.setPosition(x, y);
    centerText.setText(ss.str().c_str());
    centerText.Draw();

    glEnable(GL_DEPTH_TEST);

    if (lightning)
    {
        glEnable(GL_LIGHTING);
    }
}

void drawGameOverScreen()
{
    if (!gameOver)
        return;

    std::wstringstream ss;

    ss << L"GAME OVER\n"
        << L"\n"
        << L"Final Score: " << score << L"\n"
        << L"Best Score: " << bestScore << L"\n"
        << L"\n"
        << L"Press R to restart\n";

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    int blockWidth = 800;
    int blockHeight = 260;

    int x = gl.getWidth() / 2 - blockWidth / 2;
    int y = gl.getHeight() / 2 - blockHeight / 2;

    gameOverText.setPosition(x, y);
    gameOverText.setText(ss.str().c_str());
    gameOverText.Draw();

    glEnable(GL_DEPTH_TEST);

    if (lightning)
    {
        glEnable(GL_LIGHTING);
    }
}

void drawShieldPowerUp(const ShieldPowerUp& s)
{
    if (!s.active)
        return;

    glPushMatrix();

    glTranslated(s.x, s.y, s.z);
    glRotated(s.rot, 0, 0, 1);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(3.0f);

    glColor4f(0.2f, 0.8f, 1.0f, 0.75f);

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 40; i++)
    {
        double angle = i * 2.0 * 3.1415926535 / 40.0;
        glVertex3d(cos(angle) * 0.28, sin(angle) * 0.28, 0.0);
    }
    glEnd();

    glBegin(GL_LINES);
    glVertex3d(0.0, 0.36, 0.0);
    glVertex3d(0.0, -0.36, 0.0);

    glVertex3d(-0.36, 0.0, 0.0);
    glVertex3d(0.36, 0.0, 0.0);
    glEnd();

    glLineWidth(1.0f);

    glDisable(GL_BLEND);

    if (lightning)
        glEnable(GL_LIGHTING);

    glPopMatrix();
}

void drawPlayerShield()
{
    if (!shieldActive)
        return;

    glPushMatrix();

    glTranslated(playerX, playerY, playerZ);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    double pulse = 0.65 + 0.25 * sin(full_time * 8.0);
    float alpha = static_cast<float>(0.25 * pulse);

    glLineWidth(2.5f);
    glColor4f(0.1f, 0.75f, 1.0f, alpha);

    double r = 0.75;

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 72; i++)
    {
        double angle = i * 2.0 * 3.1415926535 / 72.0;
        glVertex3d(cos(angle) * r, sin(angle) * r, 0.0);
    }
    glEnd();

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 72; i++)
    {
        double angle = i * 2.0 * 3.1415926535 / 72.0;
        glVertex3d(cos(angle) * r, 0.0, sin(angle) * r);
    }
    glEnd();

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 72; i++)
    {
        double angle = i * 2.0 * 3.1415926535 / 72.0;
        glVertex3d(0.0, cos(angle) * r, sin(angle) * r);
    }
    glEnd();

    glLineWidth(1.0f);

    glDisable(GL_BLEND);

    if (lightning)
        glEnable(GL_LIGHTING);

    glPopMatrix();
}

void drawAmmoPowerUp(const AmmoPowerUp& a)
{
    if (!a.active)
        return;

    glPushMatrix();

    glTranslated(a.x, a.y, a.z);
    glRotated(a.rot, 0, 0, 1);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(3.0f);

    glColor4f(1.0f, 0.85f, 0.15f, 0.80f);

    double r = 0.30;

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 5; i++)
    {
        double angle = i * 2.0 * 3.1415926535 / 5.0 + 3.1415926535 / 2.0;
        glVertex3d(cos(angle) * r, sin(angle) * r, 0.0);
    }
    glEnd();

    glBegin(GL_LINES);
    glVertex3d(-0.22, 0.0, 0.0);
    glVertex3d(0.22, 0.0, 0.0);
    glEnd();

    glLineWidth(1.0f);

    glDisable(GL_BLEND);

    if (lightning)
        glEnable(GL_LIGHTING);

    glPopMatrix();
}

void Render(double delta_time)
{
    full_time += delta_time;
    updateGame(delta_time);

    // Настройка камеры и света
    if (gl.isKeyPressed('F')) // если нажата F - свет из камеры
    {
        light.SetPosition(camera.x(), camera.y(), camera.z());
    }
    setupSpaceCamera(delta_time);

    glGetFloatv(GL_MODELVIEW_MATRIX, view_matrix);

    light.SetUpLight();

    // Фоновое освещение, чтобы объекты не пропадали в темноте
    GLfloat globalAmbient[] = { 0.25f, 0.25f, 0.25f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

    // Оси лучше выключить для игры
    // gl.DrawAxes();

    glBindTexture(GL_TEXTURE_2D, 0);

    // Включаем нормализацию нормалей
    // чтобы glScaled не влияли на них.

    glEnable(GL_NORMALIZE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    // Переключаем режимы (см void switchModes(OpenGL *sender, KeyEventArg arg))
    if (lightning)
        glEnable(GL_LIGHTING);
    if (texturing)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0); // Сбрасываем текущую текстуру
    }

    if (alpha)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    //=============НАСТРОЙКА МАТЕРИАЛА==============

    // Настройка материала, все что рисуется ниже будет иметь этот материал.
    // Массивы с настройками материала
    float amb[] = {0.2, 0.2, 0.1, 1.};
    float dif[] = {0.4, 0.65, 0.5, 1.};
    float spec[] = {0.9, 0.8, 0.3, 1.};
    float sh = 0.2f * 256;

    // Фоновая
    glMaterialfv(GL_FRONT, GL_AMBIENT, amb);
    // Дифузная
    glMaterialfv(GL_FRONT, GL_DIFFUSE, dif);
    // Зеркальная
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    // Размер блика
    glMaterialf(GL_FRONT, GL_SHININESS, sh);

    // Сглаживание освещения
    glShadeModel(GL_SMOOTH); // закраска по Гуро
                             //(GL_SMOOTH - плоская закраска)

    //============ РИСОВАТЬ ТУТ ==============

    glDisable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);

    drawStars();
    drawPlayerShip();
    drawPlayerShield();

    for (const auto& l : lasers)
    {
        drawLaser(l);
    }

    for (const auto& a : asteroids)
    {
        drawAsteroid(a);
    }
    for (const auto& s : shieldPowerUps)
    {
        drawShieldPowerUp(s);
    }

    for (const auto& a : ammoPowerUps)
    {
        drawAmmoPowerUp(a);
    }
    drawParticles();
  
    //================Сообщение в верхнем левом углу=======================
    //glActiveTexture(GL_TEXTURE0);
    // Переключаемся на матрицу проекции
    glMatrixMode(GL_PROJECTION);
    // Сохраняем текущую матрицу проекции с перспективным преобразованием
    glPushMatrix();
    // Загружаем единичную матрицу в матрицу проекции
    glLoadIdentity();

    // Устанавливаем матрицу параллельной проекции
    glOrtho(0, gl.getWidth() - 1, 0, gl.getHeight() - 1, 0, 1);
    
    // Переключаемся на матрицу MODELVIEW
    glMatrixMode(GL_MODELVIEW);
    // Сохраняем матрицу
    glPushMatrix();
    // Сбрасываем все трансформации и настройки камеры загрузкой единичной матрицы
    glLoadIdentity();

    // Нарисованное тут находится в 2D системе координат
    // Нижний левый угол окна - точка (0,0)
    // Верхний правый угол (ширина_окна - 1, высота_окна - 1)

    std::wstringstream ss;

    ss << L"SPACE HUNTER\n"
        << L"Score: "
        << std::setw(4) << std::setfill(L'0') << score
        << std::setfill(L' ') << L"\n";

    ss << L"Best:  "
        << std::setw(4) << std::setfill(L'0') << bestScore
        << std::setfill(L' ') << L"\n";

     ss << L"HP: " << hp << L"\n";
     ss << L"Ammo: ";

    if (infiniteAmmoActive)
    {
        ss << L"INF\n";
    }
    else
    {
        ss << currentAmmo << L"/" << maxAmmo << L"\n";
    }
       ss << L"Level: " << level << L"\n"
        << L"\n"
        << L"WASD - movement\n"
        << L"SPACE - shoot\n"
        << L"R - restart\n"
        << L"P - pause\n";

       ss << L"Reloading: " << std::fixed << std::setprecision(1) << reloadTimer << L"s\n";
    if (shieldActive)
    {
        ss << L"Shield: " << std::fixed << std::setprecision(1) << shieldTimer << L"s\n";
    }




    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    if (gameStarted && !gameOver) {
        text.setPosition(15, gl.getHeight() - 15 - 380);
        text.setText(ss.str().c_str());
        text.Draw(); 

    }

    drawGameOverScreen();
    drawStartScreen();
    drawPauseScreen();

    glEnable(GL_DEPTH_TEST);

    if (lightning)
    {
        glEnable(GL_LIGHTING);
    }

     //Восстанавливаем матрицу проекции на перспективу, которую сохраняли ранее.
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}
