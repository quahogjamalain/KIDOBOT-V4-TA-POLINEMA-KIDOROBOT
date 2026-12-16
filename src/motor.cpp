#include <Arduino.h>

constexpr uint8_t mot_1a = 27;
constexpr uint8_t mot_1b = 26;
constexpr uint8_t mot_2a = 33;
constexpr uint8_t mot_2b = 25;
constexpr uint8_t drv_sleep = 32;


const uint8_t motor_pin[4] = {mot_1a, mot_1b, mot_2a, mot_2b};
const uint8_t pwm_channel[4] = {15, 14, 13, 12};

constexpr int pwm_freq = 10000;
constexpr int pwm_res = 8;

enum class dir_robot : uint8_t {
    FWD,
    BWD,
    ROT_LEFT,
    ROT_RIGHT
};

void init_motor(const uint8_t *pin_cfg, const uint8_t *channel_cfg){
    for(uint8_t i = 0; i < 4; i++){
        ledcSetup(channel_cfg[i], pwm_freq, pwm_res);
        ledcAttachPin(pin_cfg[i], channel_cfg[i]);
    }
}

void move_motor(dir_robot move_type){
    switch(move_type){
        case dir_robot::FWD:
            break;
        case dir_robot::BWD:
            break;
        case dir_robot::ROT_LEFT:
            break;
        case dir_robot::ROT_RIGHT:
            break;
    }
}

void setup(){
    Serial.begin(115200);
    pinMode(drv_sleep, OUTPUT);
    digitalWrite(drv_sleep, HIGH); // aktifin pin sleep drv motor 

    init_motor(motor_pin, pwm_channel);
    ledcWrite(pwm_channel[0], 0);
    ledcWrite(pwm_channel[1], 0);
    ledcWrite(pwm_channel[2], 0);
    ledcWrite(pwm_channel[3], 0);

    delay(3000);

    ledcWrite(pwm_channel[0], 200); // testing salah satu motor mau jalan atau ngga
    ledcWrite(pwm_channel[1], 0);
}

void loop(){
    if (Serial.available() > 0) {
        String command = Serial.readStringUntil('\n');
        command.trim(); // Remove any extra whitespace or newline characters

        if (command == "FWD") {
            move_motor(dir_robot::FWD);
        } else if (command == "BWD") {
            move_motor(dir_robot::BWD);
        } else if (command == "ROT_LEFT") {
            move_motor(dir_robot::ROT_LEFT);
        } else if (command == "ROT_RIGHT") {
            move_motor(dir_robot::ROT_RIGHT);
        } else {
            Serial.println("Invalid command");
        }
    }
}