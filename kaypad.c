#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"

// Define os pinos GPIO para as linhas e colunas
// Certifique-se de que a ordem corresponde à sua fiação física
const int row_pins[4] = {18, 19, 20, 4};
const int col_pins[4] = {9, 8, 16, 17};

// Define o mapa de caracteres do teclado
const char keys[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// Função para inicializar os pinos GPIO
void init_keypad_pins() {
    // Configura os pinos das linhas como SAÍDA (OUTPUT)
    for (int i = 0; i < 4; i++) {
        gpio_init(row_pins[i]);
        gpio_set_dir(row_pins[i], GPIO_OUT);
        gpio_put(row_pins[i], 1); // Garante que comecem em nível ALTO
    }

    // Configura os pinos das colunas como ENTRADA (INPUT) com PULL-UP
    // O pull-up é essencial para que o pino leia HIGH quando não pressionado
    for (int i = 0; i < 4; i++) {
        gpio_init(col_pins[i]);
        gpio_set_dir(col_pins[i], GPIO_IN);
        gpio_pull_up(col_pins[i]);
    }
}

// Função que escaneia o teclado e retorna o caractere pressionado
char scan_keypad() {
    for (int r = 0; r < 4; r++) {
        // Ativa a linha atual colocando-a em nível BAIXO (LOW)
        gpio_put(row_pins[r], 0);

        // Verifica cada coluna para ver se um botão foi pressionado
        for (int c = 0; c < 4; c++) {
            // Se o pino da coluna ler LOW, o botão na interseção foi pressionado
            if (gpio_get(col_pins[c]) == 0) {
                char pressed_key = keys[r][c];
                
                // Espera um pouco para evitar "debounce" (leituras múltiplas)
                sleep_ms(200); 

                // Espera a tecla ser solta antes de continuar
                while(gpio_get(col_pins[c]) == 0);

                // Restaura a linha para nível ALTO antes de retornar
                gpio_put(row_pins[r], 1);

                return pressed_key;
            }
        }
        
        // Restaura a linha atual para nível ALTO
        gpio_put(row_pins[r], 1);
    }
    
    // Retorna um caractere nulo se nenhuma tecla for pressionada
    return '\0'; 
}


int main() {
    // Inicializa a comunicação serial USB para podermos ver o output no computador
    stdio_init_all();
    
    // Aguarda um pouco para dar tempo de conectar o monitor serial
    sleep_ms(5000);
    printf("Hello, Serial!\n");
    printf("Iniciando leitor de teclado matricial em C...\n");

    // Inicializa os pinos GPIO do teclado
    init_keypad_pins();

    // Inicializa o LED no GPIO 13
    const uint LED_PIN = 13;
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    // Variáveis para controle do tempo do LED
    absolute_time_t led_on_time = get_absolute_time();
    bool led_state = false;

    // Loop infinito
    while (1) {
        char key = scan_keypad();

        if (key != '\0') {
            printf("Tecla Pressionada: %c\n", key);
        }

        // Controle do LED: ligado por 50ms, desligado por 9950ms
        absolute_time_t now = get_absolute_time();
        if (!led_state && absolute_time_diff_us(led_on_time, now) >= 950000) {
            gpio_put(LED_PIN, 1); // Liga o LED
            led_on_time = now;
            led_state = true;
        } else if (led_state && absolute_time_diff_us(led_on_time, now) >= 50000) {
            gpio_put(LED_PIN, 0); // Desliga o LED
            led_on_time = now;
            led_state = false;
        }

        // Pequeno delay para não sobrecarregar o processador
        sleep_ms(5);
    }

    return 0;
}