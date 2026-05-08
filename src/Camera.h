#pragma once

#include <glm/glm.hpp>

// =============================================================================
// Camera.h
// Implementasi First-Person Flying Camera (Free-Look Camera).
// Mengelola:
//   - Navigasi translasi: WASD (maju, mundur, kiri, kanan)
//   - Navigasi rotasi  : Mouse Pitch (atas-bawah) dan Yaw (kiri-kanan)
//   - Matriks View     : dihasilkan via glm::lookAt
//   - Matriks Projection: Perspective via glm::perspective
// =============================================================================

// Enum arah gerakan untuk mengisolasi logika input dari logika kamera.
enum class CameraMovement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,    // Terbang ke atas (Q)
    DOWN   // Terbang ke bawah (Z)
};

// Nilai default untuk parameter kamera.
constexpr float YAW_DEFAULT        = -90.0f; // Menghadap sumbu -Z (ke dalam scene)
constexpr float PITCH_DEFAULT      =   0.0f;
constexpr float SPEED_DEFAULT      =   3.5f; // Unit per detik
constexpr float SENSITIVITY_DEFAULT=   0.1f; // Faktor sensitivitas mouse
constexpr float FOV_DEFAULT        =  45.0f; // Field of View dalam derajat
constexpr float NEAR_PLANE         =   0.1f;
constexpr float FAR_PLANE          = 100.0f;

class Camera {
public:
    // -------------------------------------------------------------------------
    // Atribut posisi dan orientasi kamera di ruang 3D.
    // -------------------------------------------------------------------------
    glm::vec3 position;   // Posisi kamera di dunia
    glm::vec3 front;      // Vektor arah pandang (ke depan)
    glm::vec3 up;         // Vektor atas kamera (dihitung ulang setiap update)
    glm::vec3 right;      // Vektor kanan kamera (dihitung ulang setiap update)
    glm::vec3 worldUp;    // Sumbu Y global (0,1,0) sebagai referensi

    // Sudut Euler untuk rotasi kamera.
    float yaw;            // Rotasi horizontal (kiri-kanan)
    float pitch;          // Rotasi vertikal (atas-bawah), dikunci ±89° untuk stabilitas

    // Parameter kamera.
    float movementSpeed;
    float mouseSensitivity;
    float fov;            // Field of View (zoom in/out dengan scroll)

    // -------------------------------------------------------------------------
    // Konstruktor dengan parameter posisi awal.
    // -------------------------------------------------------------------------
    explicit Camera(glm::vec3 startPosition = glm::vec3(0.0f, 1.5f, 5.0f),
                    glm::vec3 up            = glm::vec3(0.0f, 1.0f, 0.0f),
                    float     startYaw      = YAW_DEFAULT,
                    float     startPitch    = PITCH_DEFAULT);

    // -------------------------------------------------------------------------
    // Menghasilkan matriks View (transformasi dunia ke ruang kamera).
    // Digunakan di shader sebagai uniform "uView".
    // -------------------------------------------------------------------------
    glm::mat4 getViewMatrix() const;

    // -------------------------------------------------------------------------
    // Menghasilkan matriks Projection (perspektif / FOV).
    // Parameter aspectRatio = lebar / tinggi viewport.
    // Digunakan di shader sebagai uniform "uProj".
    // -------------------------------------------------------------------------
    glm::mat4 getProjectionMatrix(float aspectRatio) const;

    // -------------------------------------------------------------------------
    // Memproses input keyboard untuk translasi kamera.
    // Dipanggil setiap frame dari processInput().
    // deltaTime digunakan agar kecepatan konsisten di semua framerate.
    // -------------------------------------------------------------------------
    void processKeyboard(CameraMovement direction, float deltaTime);

    // -------------------------------------------------------------------------
    // Memproses pergerakan mouse untuk rotasi Yaw dan Pitch.
    // xOffset dan yOffset adalah selisih posisi mouse dari frame sebelumnya.
    // constrainPitch = true mencegah kamera "terbalik" saat pitch > 90°.
    // -------------------------------------------------------------------------
    void processMouseMovement(float xOffset, float yOffset,
                              bool constrainPitch = true);

    // -------------------------------------------------------------------------
    // Memproses scroll mouse untuk zoom (mengubah FOV).
    // -------------------------------------------------------------------------
    void processMouseScroll(float yOffset);

private:
    // Menghitung ulang vektor front, right, dan up dari sudut Euler (yaw, pitch).
    // Dipanggil setiap kali yaw atau pitch berubah.
    void updateCameraVectors();
};
