#include <numbers>
#include <SFML/Graphics.hpp>

constexpr float WINDOW_WIDTH  = 800.f;
constexpr float WINDOW_HEIGHT = 800.f;

constexpr sf::Color BACKGROUND_COLOR = sf::Color(16, 16, 16);
constexpr sf::Color FOREGROUND_COLOR = sf::Color(80, 255, 80);
constexpr float NEAR_PLANE = 0.01f;

struct Transform
{
    sf::Vector3f position{0.f, 0.f, 0.f};
    sf::Vector3f rotation{0.f, 0.f, 0.f};
    sf::Vector3f scale{1.f, 1.f, 1.f};
};

struct Mesh
{
    std::vector<sf::Vector3f> vertices;
    std::vector<std::vector<int>> faces;
    Transform transform;
};

struct Camera
{
    sf::Vector3f position{0.f, 0.f, -1.f};
    float yaw{0.f};
    float pitch{0.f};
};

const std::vector<sf::Vector3f> vs{
    sf::Vector3(0.25f, 0.25f, .25f ),
    sf::Vector3(-0.25f, 0.25f, .25f  ),
    sf::Vector3(-0.25f, -0.25f, .25f ),
    sf::Vector3(0.25f, -0.25f, .25f ),

    sf::Vector3(0.25f, 0.25f, -.25f ),
    sf::Vector3(-0.25f, 0.25f, -.25f  ),
    sf::Vector3(-0.25f, -0.25f, -.25f ),
    sf::Vector3(0.25f, -0.25f, -.25f )
};

const std::vector<std::vector<int>> fs{
    // Back face
    {2, 1, 0},   {0, 3, 2},
    // Right face
    {6, 5, 1},   {1, 2, 6},
    // Front face
    {7, 4, 5},   {5, 6, 7},
    // Left face
    {3, 0, 4},   {4, 7, 3},
    // Top face
    {6, 2, 3},   {3, 7, 6},
    // Bottom face
    {1, 5, 4},   {4, 0, 1}
};

std::vector<sf::Vector3f> clipTriangleNearPlane(const sf::Vector3f& a, const sf::Vector3f& b, const sf::Vector3f& c)
{
    const std::vector<sf::Vector3f> input{ a, b, c };
    std::vector<sf::Vector3f> output;

    for (size_t i = 0; i < input.size(); ++i)
    {
        const sf::Vector3f& current = input[i];
        const sf::Vector3f& next    = input[(i + 1) % input.size()];

        const bool currentInside = current.z > NEAR_PLANE;
        const bool nextInside    = next.z > NEAR_PLANE;

        if (currentInside)
            output.push_back(current);

        if (currentInside != nextInside)
        {
            const float t = (NEAR_PLANE - current.z) / (next.z - current.z);
            output.push_back(current + (next - current) * t);
        }
    }

    return output;
}

void drawPoint(sf::RenderWindow& window, sf::RectangleShape& shape, sf::Vector2f position)
{
    shape.setSize(sf::Vector2f(10.f, 10.f));
    shape.setPosition(position - shape.getSize() / 2.f);
    shape.setFillColor(FOREGROUND_COLOR);

    window.draw(shape);
}

sf::Vector2f screen(const sf::Vector2f& p)
{
    return sf::Vector2f(
        (p.x + 1.0f) / 2.0f * WINDOW_WIDTH,
        (1.0f - (p.y + 1.0f) / 2.0f) * WINDOW_HEIGHT
    );
}

sf::Vector2f project(const sf::Vector3f& p)
{
    return sf::Vector2f{
        p.x / p.z,
        p.y / p.z
    };
}

sf::Vector3f translate_z(const sf::Vector3f& p, float dz) noexcept
{
    return sf::Vector3f{
        p.x,
        p.y,
        p.z + dz
        };
}

#pragma region Rotation

sf::Vector3f rotate_xz(const sf::Vector3f& p, float angle)
{
    const float c = std::cosf(angle);
    const float s = std::sinf(angle);

    return sf::Vector3f{
        p.x * c - p.z * s,
        p.y,
        p.x * s + p.z * c
    };
}

sf::Vector3f rotate_yz(const sf::Vector3f& p, float angle)
{
    const float c = std::cosf(angle);
    const float s = std::sinf(angle);

    return sf::Vector3f{
        p.x,
        p.y * c - p.z * s,
        p.y * s + p.z * c
    };
}

sf::Vector3f rotate_xy(const sf::Vector3f& p, float angle)
{
    const float c = std::cosf(angle);
    const float s = std::sinf(angle);

    return sf::Vector3f{
        p.x * c - p.y * s,
        p.x * s + p.y * c,
        p.z
    };
}

#pragma endregion Rotation

void line(sf::RenderWindow& window ,sf::VertexArray& vtx, const sf::Vector2f& p1, const sf::Vector2f& p2)
{
    vtx[0].position = p1;
    vtx[1].position = p2;

    vtx[0].color = FOREGROUND_COLOR;
    vtx[1].color = FOREGROUND_COLOR;

    window.draw(vtx);
}

void triangle(sf::RenderWindow& window, sf::VertexArray& vtx, const sf::Vector2f& p1, const sf::Vector2f& p2, const sf::Vector2f& p3)
{
    vtx[0].position = p1;
    vtx[1].position = p2;
    vtx[2].position = p3;

    vtx[0].color = sf::Color::Red;
    vtx[1].color = sf::Color::Green;
    vtx[2].color = sf::Color::Blue;

    window.draw(vtx);
}

sf::Vector3f cross(const sf::Vector3f& a, const sf::Vector3f& b)
{
    return sf::Vector3f{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

float dot(const sf::Vector3f& a, const sf::Vector3f& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

sf::Vector3f worldToCamera(const sf::Vector3f& p, const Camera& cam)
{
    sf::Vector3f rel = p - cam.position;
    sf::Vector3f afterYaw   = rotate_xz(rel, -cam.yaw);
    sf::Vector3f afterPitch = rotate_yz(afterYaw, -cam.pitch);
    return afterPitch;
}

void handleCameraInput(Camera& cam, float dt)
{
    const float speed = 1.5f * dt;

    sf::Vector3f forward{ -std::sinf(cam.yaw), 0.f, std::cosf(cam.yaw) };
    sf::Vector3f right{ std::cosf(cam.yaw), 0.f, std::sinf(cam.yaw) };

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) cam.position += forward * speed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) cam.position -= forward * speed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) cam.position += right * speed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) cam.position -= right * speed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space))  cam.position.y += speed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) cam.position.y -= speed;
}

void handleMouseLook(sf::RenderWindow& window, Camera& cam)
{
    const sf::Vector2i center{ (int)WINDOW_WIDTH / 2, (int)WINDOW_HEIGHT / 2 };
    const sf::Vector2i delta = sf::Mouse::getPosition(window) - center;

    const float sensitivity = 0.003f;
    cam.yaw   -= delta.x * sensitivity;
    cam.pitch += delta.y * sensitivity;

    const float limit = std::numbers::pi / 2.f - 0.01f;
    cam.pitch = std::clamp(cam.pitch, -limit, limit);

    sf::Mouse::setPosition(center, window);
}

Mesh makeCube(sf::Vector3f position = {0.f, 0.f, 0.f}, sf::Vector3f scale = {1.f, 1.f, 1.f})
{
    constexpr float h = 0.5f;

    return Mesh{
            {
                {  h,  h,  h }, { -h,  h,  h }, { -h, -h,  h }, {  h, -h,  h },
                {  h,  h, -h }, { -h,  h, -h }, { -h, -h, -h }, {  h, -h, -h },
            },
            {
                {2, 1, 0}, {0, 3, 2},
                {6, 5, 1}, {1, 2, 6},
                {7, 4, 5}, {5, 6, 7},
                {3, 0, 4}, {4, 7, 3},
                {6, 2, 3}, {3, 7, 6},
                {1, 5, 4}, {4, 0, 1}
            },
            Transform{ position, {0.f, 0.f, 0.f}, scale }
    };
}


sf::Vector3f applyTransform(const sf::Vector3f& p, const Transform& t)
{
    sf::Vector3f result{ p.x * t.scale.x, p.y * t.scale.y, p.z * t.scale.z };

    result = rotate_xz(result, t.rotation.y); // yaw
    result = rotate_yz(result, t.rotation.x); // pitch
    result = rotate_xy(result, t.rotation.z); // roll

    return result + t.position;
}

void drawMesh(sf::RenderWindow& window, sf::VertexArray& vtx, const Mesh& mesh, const Camera& cam)
{
    for (const auto& f : mesh.faces)
    {
        const sf::Vector3f a = worldToCamera(applyTransform(mesh.vertices[f[0]], mesh.transform), cam);
        const sf::Vector3f b = worldToCamera(applyTransform(mesh.vertices[f[1]], mesh.transform), cam);
        const sf::Vector3f c = worldToCamera(applyTransform(mesh.vertices[f[2]], mesh.transform), cam);

        const sf::Vector3f normal = cross(b - a, c - a);
        if (dot(normal, a) <= 0.f)
            continue;

        const auto clipped = clipTriangleNearPlane(a, b, c);
        if (clipped.size() < 3)
            continue;

        for (size_t i = 1; i + 1 < clipped.size(); ++i)
        {
            triangle(window, vtx,
                screen(project(clipped[0])),
                screen(project(clipped[i])),
                screen(project(clipped[i + 1])));
        }
    }
}

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({ (unsigned)WINDOW_WIDTH, (unsigned)WINDOW_HEIGHT }),
        "3D Renderer"
    );
    window.setFramerateLimit(60);

    window.setMouseCursorVisible(false);
    window.setMouseCursorGrabbed(true);
    sf::Mouse::setPosition({ (int)WINDOW_WIDTH / 2, (int)WINDOW_HEIGHT / 2 }, window);

    float dz{1.f};
    float angleY{0.f};
    float angleX{0.f};
    sf::RectangleShape shape{};
    sf::VertexArray vertices(sf::PrimitiveType::Triangles, 3);

    sf::Clock clock;

    Camera cam{};

    std::vector<Mesh> scene = {
        makeCube({ 0.f,  0.f, 0.f }),
        makeCube({ 1.5f, 0.f, 0.f }),
        makeCube({-1.5f, 0.f, 0.f }, { 0.5f, 2.f, 0.5f }),
        makeCube({ 0.f,  0.f, 2.f }, { 0.3f, 0.3f, 0.3f }),
    };

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        float dt = clock.restart().asSeconds();


        handleCameraInput(cam, dt);
        handleMouseLook(window, cam);


        scene[0].transform.rotation.y += std::numbers::pi * dt;       // tourne sur Y
        scene[0].transform.rotation.x += 0.5f * std::numbers::pi * dt;

        window.clear(sf::Color::Black);

        //dz += 1.f * dt;
        angleY += std::numbers::pi * dt;
        angleX += 0.5f * std::numbers::pi * dt;


        std::vector<const Mesh*> sorted;
        for (const auto& mesh : scene)
            sorted.push_back(&mesh);

        std::sort(sorted.begin(), sorted.end(), [&cam](const Mesh* a, const Mesh* b)
        {
            const auto da = a->transform.position - cam.position;
            const auto db = b->transform.position - cam.position;

            const float distA = da.x * da.x + da.y * da.y + da.z * da.z;
            const float distB = db.x * db.x + db.y * db.y + db.z * db.z;

            return distA > distB;
        });

        for (const auto* mesh : sorted)
            drawMesh(window, vertices, *mesh, cam);

        window.display();
    }

    return 0;
}
