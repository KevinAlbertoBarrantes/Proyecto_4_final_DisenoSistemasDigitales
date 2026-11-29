#Makefile para compilar y flashear el renderizador 3D Q16.16 desde terminal
#Usa arduino-cli para evitar abrir el entorno grafico de Arduino IDE

#Placa destino: ESP32-S3 con puerto serie USB CDC habilitado al arrancar
FQBN        ?= esp32:esp32:esp32s3:CDCOnBoot=cdc

#Puerto serie asignado por Linux al ESP32-S3 SuperMini
PORT        ?= /dev/ttyACM0
BAUD        ?= 115200

BUILD_DIR   := build
SKETCH_DIR  := .

GREEN       := \033[0;32m
YELLOW      := \033[1;33m
NC          := \033[0m

.PHONY: all build upload run monitor clean check-port

#Objetivo por defecto al ejecutar 'make'
all: build

build:
	@echo "$(GREEN)[BUILD] Compilando para $(FQBN)...$(NC)"
	arduino-cli compile \
		--fqbn $(FQBN) \
		--output-dir $(BUILD_DIR) \
		--warnings default \
		$(SKETCH_DIR)
	@echo "$(GREEN)[OK] Binarios generados en ./$(BUILD_DIR)/$(NC)"

#Carga el binario compilado al microcontrolador por USB
upload: build check-port
	@echo "$(GREEN)[UPLOAD] Subiendo firmware en $(PORT)...$(NC)"
	arduino-cli upload \
		-p $(PORT) \
		--fqbn $(FQBN) \
		--input-dir $(BUILD_DIR)

#Compila, sube y abre el monitor serie en un solo paso ('make run')
run: upload monitor

monitor: check-port
	@echo "$(YELLOW)[MONITOR] Conectado a $(PORT) a $(BAUD) baudios (Ctrl+C para salir)...$(NC)"
	arduino-cli monitor -p $(PORT) -c baudrate=$(BAUD)

check-port:
	@if [ ! -e "$(PORT)" ]; then \
		echo "$(YELLOW)[AVISO] No se encontro $(PORT). Puertos disponibles:$(NC)"; \
		arduino-cli board list; \
		exit 1; \
	fi

clean:
	@echo "$(YELLOW)[CLEAN] Borrando carpeta $(BUILD_DIR)...$(NC)"
	rm -rf $(BUILD_DIR)
