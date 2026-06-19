# Jogo FutDog

Um jogo simples baseado em grid e renderizado em perspectiva isométrica usando OpenGL e C++.

## Participantes 

Rodrigo Augusto Schonardt

## Como Jogar

O objetivo do jogo é guiar a bola até o **Alvo** (`2`), desviando dos **Buracos** (`4`) e dos **Cachorros** (`1`) que se movem a cada segundo.

* **W, A, S, D**: Movimentar a bola / Usar a pá.
* **Espaço**: Coletar uma **Pá** (`3`) quando estiver sobre ela.
* **Esc**: Reiniciar o jogo.

## Configuração do Mapa

O mapa pode ser customizado no arquivo [config.txt](file:///Users/rodrigoschonardt/CLionProjects/tiles-vivencial/config.txt). A primeira linha define as dimensões (ex: `15 15`) e as linhas seguintes contêm os IDs dos tiles:
* `-1`: Posição inicial do jogador
* `0`: Grama
* `1`: Cachorro (perigo!)
* `2`: Objetivo (vitória!)
* `3`: Pá (item coletável)
* `4`: Buraco (obstáculo)

## Como Rodar

### Pré-requisitos
Instale as dependências necessárias (OpenGL, GLFW, GLEW, GLM e CMake).

### Compilar e Executar
A partir da raiz do projeto, execute os seguintes comandos no terminal:
```bash
mkdir -p build
cd build
cmake ..
make
cd ..
./build/codigo
```