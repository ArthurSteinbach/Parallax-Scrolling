# Atividade Vivencial 2 - Parallax Scrolling

## Descrição
Implementação do efeito de Parallax Scrolling utilizando OpenGL (GLFW e GLAD). O cenário é composto por múltiplas camadas que se deslocam em velocidades diferentes de acordo com o movimento do personagem, criando uma ilusão de profundidade.

## Controles
- Setas Direita / Esquerda: Movem o personagem no eixo X e deslocam as camadas do fundo (Parallax).
- Setas Cima / Baixo: Movem o personagem no eixo Y.
- ESC: Encerra a aplicação.

## Como compilar e executar (MinGW)
Para compilar o projeto no Windows utilizando o compilador GCC/G++, abra o terminal na raiz da pasta do projeto e execute:

g++.exe -fdiagnostics-color=always -g "M4_Atividade.cpp" "Dependencies\GLAD\src\glad.c" "Common\stb_image.cpp" "-IDependencies\GLAD\include" "-IDependencies\glfw-3.4.bin.WIN64\include" "-IDependencies\glm" "-ICommon\include" "-ICommon" "-LDependencies\glfw-3.4.bin.WIN64\lib-mingw-w64" -lglfw3dll -lopengl32 -o "M4_Atividade.exe"

Após compilar com sucesso, execute o comando abaixo para abrir o jogo:
.\M4_Atividade.exe