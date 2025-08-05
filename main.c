// Bibliotecas principais
#include "raylib.h"     // Biblioteca gráfica usada para renderizar o jogo
#include <stdio.h>      // Entrada e saída padrão
#include <stdlib.h>     // Funções gerais
#include <stdbool.h>    // Permite usar o tipo booleano 'bool' (true/false)
#include <string.h>     // Manipulação de strings

// === DEFINIÇÕES GERAIS ===

//Dimensões da janela do jogo
#define LARGURA 1200                // Largura da janela em pixels
#define ALTURA 860                  // Altura da janela em pixels
#define ALTURA_BARRA_STATUS 60      // Altura da barra de status (vidas, score etc)

//Configurações do jogo
#define FPS 60                      // Frames por segundo (taxa de atualização)
#define VELOCIDADE_JOGADOR 3        // Velocidade de movimento do jogador (pixels por frame)

//Configuração dos inimigos
#define MAX_INIMIGOS 25             // Quantidade máxima de inimigos na fase
#define CAMINHANDO 2                // Estado de movimento dos inimigos

//Área de ataque do jogador
#define ATAQUE_LARGURA 30            // Largura da área de ataque
#define ATAQUE_ALTURA 30            // Altura da área de ataque

//Fases,jogadores e itens
#define TOTAL_FASES 4               // Número total de fases no jogo
#define TAMANHO 20                  // Tamanho máximo para strings (ex: nome do jogador)
#define JOGADORES 5                 // Número de jogadores exibidos no ranking
#define MAX_ITENS 100               // Quantidade máxima de itens

// Tamanho da matriz do mapa
#define LINHAS 16    // Número de linhas da matriz do mapa
#define COLUNAS 24   // Número de colunas da matriz do mapa



// Nome digitado pelo jogador
char nomeJogador[TAMANHO] = {0};    // Armazena o nome do jogador para o ranking


/*
=============================================================
                            GAME
=============================================================
*/



//Direções possíveis para o jogador e inimigos no mapa
typedef enum {
    NORTE,
    SUL,
    LESTE,
    OESTE
 } Direcao;

//Estados possíveis do jogo (telas e fases)
typedef enum{
    MENU_INICIAL,     // Tela inicial com opções
    DIGITANDO_NOME,   // Jogador está digitando seu nome
    JOGANDO,          // Jogo em andamento
    VITORIA,          // Tela de vitória
    DERROTA,          // Tela de derrota
    RANKING,          // Tela de exibição do ranking
    MENU_PAUSA        // Menu de pausa durante o jogo
} Estado_jogo;


// Estrutura que representa o jogador
typedef struct {
    int x, y;                  // Posição atual do jogador no mapa
    Direcao direcao;           // Direção que o jogador está virado
    int vidas;                 // Quantidade de vidas restantes
    int pontuacao;             // Pontuação atual
    int temFruta;              // 1 = jogador coletou uma fruta (habilita ataque)
    int FrutaAtiva;            // 1 = fruta ainda está ativa (permite atacar)
    float tempoInvulneravel;   // Tempo de invulnerabilidade após tomar dano
    int ataqueAtivo; // 1 = efeito em andamento, 0 = não
    float tempoAtaque; // tempo restante do efeito
} Jogador;

// Estrutura que representa cada inimigo no jogo
typedef struct {
    int x, y;                  // Posição atual do inimigo no mapa
    Direcao direcao;           // Direção que o inimigo está se movendo
    int pontuacao;             // Pontuação que o jogador ganha ao derrotar
    int ativo;                 // 1 = inimigo está vivo, 0 = já foi derrotado
    int contador_movimento;   // Controla o tempo entre movimentações
    int parado;               // 1 = inimigo está parado, 0 = se movendo
    int tempoParado;          // Tempo (em frames) que o inimigo permanece parado
} Inimigo;

// Estrutura que representa um item no mapa
typedef struct {
    int x, y;      // Posição do item no mapa
    int ativo;     // 1 = item ainda está no mapa, 0 = já foi coletado
    int tipo;      // 1 = item de vida, 2 = item de fruta
} Item;

//Estrutura que armazena o layout do mapa em uma matriz de caracteres
typedef struct {
    char matriz[LINHAS][COLUNAS]; // Representação do mapa com caracteres
} Mapa;

//Estrutura usada para armazenar o nome e pontuação de um jogador no ranking
typedef struct{
char nome[TAMANHO];
int score;
} TIPO_SCORE;

//FUNÇÕES\\

//Desenha jogador
void Desenha_jogador(Jogador *j, Texture2D norte, Texture2D sul, Texture2D leste, Texture2D oeste, Texture2D dano){
     Texture2D sprite;
     if (j->tempoInvulneravel > 0) {
        // Jogador está com efeito de dano, desenha o sprite de dano
        sprite = dano;
    }else {
        // Desenha sprite normal conforme direção
    // Seleciona o sprite de acordo com a direção que o jogador está virado
    if (j->direcao == NORTE)
        sprite = norte;
    else if (j->direcao == SUL)
     sprite = sul;
    else if (j->direcao == LESTE)
        sprite = leste;
    else
        sprite = oeste;
    }
// Desenha o sprite na tela, redimensionando para 50x50 e sem rotação
    DrawTexturePro(sprite,                              // Sprite completo
                   (Rectangle){0, 0, sprite.width, sprite.height}, // Área a ser desenhada do sprite
                   (Rectangle){j->x, j->y, 50, 50},       // Área na tela onde será desenhado
                   (Vector2){0, 0},                       // Origem
                   0.0f,                                  // Rotação
                   WHITE);                                // Cor
}

//Verifica se um retângulo pode se mover para uma nova posição no mapa
int PodeMoverRetangulo(Mapa *m, int x, int y, int largura, int altura) {
    int esquerda ;
    int direita;
    int cima;
    int baixo ;

    // Verifica se ultrapassa os limites da tela
    if (x < 0) return 0;
    if (y < ALTURA_BARRA_STATUS) return 0;
    if (x + largura > LARGURA) return 0;
    if (y + altura > ALTURA) return 0;

    // Converte coordenadas em pixels para índices da matriz
    esquerda = x / 50;
    direita = (x + largura - 1) / 50;  // -1 para garantir que não pula para próxima célula antes da hora
    cima = (y - ALTURA_BARRA_STATUS) / 50;
    baixo = (y + altura - 1 - ALTURA_BARRA_STATUS) / 50;

    // Verifica se a posição está dentro dos limites do mapa
    if (cima < 0 || baixo >= LINHAS || esquerda < 0 || direita >= COLUNAS)
        return 0;

    // Verifica se em alguma dessas células tem parede
    if (m->matriz[cima][esquerda] == 'P') return 0;
    if (m->matriz[cima][direita] == 'P') return 0;
    if (m->matriz[baixo][esquerda] == 'P') return 0;
    if (m->matriz[baixo][direita] == 'P') return 0;

    return 1; // Movimento permitido
}

//Verifica se o jogador pode andar na direção atual,1 (VERDADEIRO) ou 0 (FALSO)
int Podemover(Jogador *j,Mapa *m) {
    int novo_x = j->x;
    int novo_y = j->y;

    // Calcula a nova posição com base na direção do jogador
    if (j->direcao == NORTE) novo_y -= 5;
    else if (j->direcao == SUL) novo_y += 5;
    else if (j->direcao == LESTE) novo_x += 5;
    else if (j->direcao == OESTE) novo_x -= 5;

    // Verifica se a nova posição é válida (sem bater em parede)
    return PodeMoverRetangulo(m, novo_x + 5, novo_y + 5, 40, 40);
}



//Controla a movimentação do jogador com base nas teclas pressionadas
void Movimenta_jogador(Jogador *l,Mapa *m){

    //Move para a direita (D ou seta)
    if(IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)){
        l->direcao = LESTE;              // Atualiza direção
        if(Podemover(l, m)){             // Verifica se pode andar sem bater
            l->x += VELOCIDADE_JOGADOR;  // Move o jogador
        }
    }

    //Move para a esquerda (A ou seta)
    if(IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)){
        l->direcao = OESTE;
        if(Podemover(l,m)){
            l->x -= VELOCIDADE_JOGADOR;
        }
    }
    //Move para cima (W ou seta)
    if(IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)){
        l->direcao = NORTE;
        if(Podemover(l,m)){
            l->y -= VELOCIDADE_JOGADOR;
        }
    }

    //Move para baixo (S ou seta)
    if(IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) {
        l->direcao = SUL;
        if(Podemover(l,m)){
            l->y += VELOCIDADE_JOGADOR;
        }
    }
}

//Lê um mapa de jogo a partir de um arquivo de texto e preenche a matriz do mapa
void CarregaMapa(Mapa *m,char *nomearquivo){
    char linha[COLUNAS+10]; // Armazena cada linha do arquivo lida temporariamente
    int i,j;

    FILE *arq = fopen(nomearquivo, "r");
    if(arq == NULL){
        printf("Erro ao abrir o arquivo do mapa\n");
        return;
    }
    // Percorre cada linha do arquivo
    for(i=0; i < LINHAS;i++){
        // Lê uma linha do arquivo para o buffer
        if(fgets(linha,sizeof(linha),arq)!= NULL){
            // Para cada coluna da linha
            for(j=0; j < COLUNAS; j++){
                m->matriz[i][j] = linha[j];
            }
        }
    }
    fclose(arq); // Fecha o arquivo após leitura
}

// Desenha um tile do mapa na posição (x, y)
void DesenhaTile(char tile, int x, int y, Texture2D chao, Texture2D pedra) {
    // Sempre desenha o chão primeiro, e por cima desenha outro elemento dependendo do caractere
    DrawTexture(chao, x, y, WHITE);
    // Verifica o tipo de tile para desenhar por cima
     if(tile == 'P'){
        DrawTexture(pedra, x, y, WHITE); // Parede
    } else if(tile == 'J'){
        DrawRectangle(x, y, 50, 50, RED); // Jogador (para teste)
    } else if(tile == 'M'){
        DrawRectangle(x, y, 50, 50, BLUE); // Inimigo
    } else if (tile == 'E'){
        DrawCircle(x + 25, y + 25, 20, PURPLE); // Fruta
    } else if (tile == 'V'){
        DrawCircle(x + 25, y + 25, 20, YELLOW); // Vida
    }
}


//Percorre toda a matriz do mapa e desenha cada célula com base no caractere
void Desenha_Mapa(Mapa *m,Texture2D chao, Texture2D pedra) {
    int i,j;
    char tile;
    int x,y;

    for(i = 0; i < LINHAS; i++) {
        for(j = 0; j < COLUNAS; j++) {
            tile = m->matriz[i][j]; //desenhar o tile dependendo do caractere
            // Calcula a posição x e y em pixels
            x = j * 50;
            y = i * 50 + ALTURA_BARRA_STATUS;
            DesenhaTile(tile, x, y, chao, pedra); // Chama a função para desenhar tile
        }
    }
}


//Localiza a posição inicial do jogador no mapa
void PosicaoJogador(Mapa *m,Jogador *j){
    int i,k;

    for(i=0; i < LINHAS; i++){
        for(k=0; k < COLUNAS; k++){
            if(m->matriz[i][k] == 'J'){
                j->x = k * 50;
                j->y = i * 50 + ALTURA_BARRA_STATUS;
                m->matriz[i][k] = ' ';  // apaga o 'J' e vira chão
                return;  // Sai da função após encontrar
            }
        }
    }
}

//Carrega os itens (Vida e Espada) do mapa para o vetor de itens
void CarregaItens(Item itens[],int *quantidade,Mapa *m){
    char tile;
    int i,j;

    *quantidade=0; // inicializa quantidade de itens com zero

    for(i=0; i < LINHAS; i++){
        for(j=0; j < COLUNAS; j++){
            tile = m->matriz[i][j];
            if(tile == 'V' || tile == 'E'){
                itens[*quantidade].x = j * 50;
                itens[*quantidade].y = i * 50 + ALTURA_BARRA_STATUS;
                itens[*quantidade].ativo = 1;
                if (tile == 'V') {
                    itens[*quantidade].tipo = 1;  // vida
                }else {
                    itens[*quantidade].tipo = 2;  // fruta
                }

                m->matriz[i][j] = ' ';  // apaga o item do mapa para não redesenhar
                (*quantidade)++;
            }
        }
    }
}

//Verifica se o jogador pegou algum item ativo
void Item_pego(Jogador *j,Item itens[],int quantidade){
    int i;
    int item_cx;
    int item_cy;

    //Percorre todos os itens que estão no vetor
    for(i=0; i < quantidade; i++){
        if(itens[i].ativo == 1){
            item_cx = itens[i].x + 25;
            item_cy = itens[i].y + 25;

            // Verifica colisão entre círculo do item e retângulo do jogador
            if (CheckCollisionCircleRec((Vector2){item_cx, item_cy}, 20,
                                        (Rectangle){j->x, j->y, 50, 50})){
                itens[i].ativo = 0;         // desativa o item (foi pego)
                if (itens[i].tipo == 1) {  // vida
                    if(j->vidas < 3){      // incrementa vida do jogador até o máximo de 3
                        j->vidas++;
                    }
                }else if(itens[i].tipo == 2) { // fruta
                    j->temFruta = 1;
                    j->FrutaAtiva = 1;         // ativa o poder da fruta para o jogador
                }
            }
        }
    }
}
//Desenha os itens ativos na tela
void DesenhaItens(Item itens[], int quantidade,Texture2D sprite_fruta,Texture2D sprite_vida){
    int i;
    int x;  // Pega posição X do item
    int y; // Pega posição Y do item

    for(i = 0; i < quantidade; i++){
        if(itens[i].ativo == 1){            // Só desenha itens ativos
            x = itens[i].x;
            y = itens[i].y;

            if(itens[i].tipo == 1) {
                //desenha o sprite de vida
                DrawTexturePro(
                    sprite_vida,  // textura do coração
                    (Rectangle){0, 0, sprite_vida.width, sprite_vida.height},
                    (Rectangle){x, y, 50, 50},  // área de destino no mapa
                    (Vector2){0, 0},            // origem no canto
                    0.0f,
                    WHITE);
            } else if(itens[i].tipo == 2){ // Se for item de fruta
              //desenha o sprite da fruta centralizado
                DrawTexturePro(
                    sprite_fruta,  // Textura da fruta
                    (Rectangle){0, 0, sprite_fruta.width, sprite_fruta.height},
                    (Rectangle){x, y, 50, 50},  // Desenha na posição do item
                    (Vector2){0, 0},
                    0.0f,
                    WHITE);
                }
            }
        }
    }

// Desenha a barra de status na parte superior da tela
void DesenhaBarraStatus(Jogador *j, int nivel,Texture2D img_coracao) {

    DrawRectangle(0, 0, LARGURA, ALTURA_BARRA_STATUS, BLACK); // fundo preto da barra
    DrawText("Vidas:", 5, 20, 25, WHITE);                     // Texto "Vidas:" antes dos corações

    int tamanho_coracao = 30; // tamanho do coração desenhado
    int espacamento = 5;      // espaço entre os corações
    int x_coracao = 50 + 60;  // posição inicial dos corações (depois do "Vidas:")
    int max_vidas = 3;
    int i;

    for (i = 0; i < j->vidas; i++) {
        if (i < j->vidas) {
            // desenha coração colorido para cada vida ativa
            DrawTexturePro(
                img_coracao,
                (Rectangle){0, 0, (float)img_coracao.width, (float)img_coracao.height},
                (Rectangle){x_coracao + i * (tamanho_coracao + espacamento), 45, tamanho_coracao, tamanho_coracao},
                (Vector2){25, 25},
                0.0f,
                WHITE
            );
        }else {
            // desenha corações apagados para as vidas que não existem
            Color cor_apagado = (Color){200, 200, 200, 100}; // cinza claro translúcido
            DrawTexturePro(
                img_coracao,
                (Rectangle){0, 0, (float)img_coracao.width, (float)img_coracao.height},
                (Rectangle){x_coracao + i * (tamanho_coracao + espacamento), 45, tamanho_coracao, tamanho_coracao},
                (Vector2){25, 25},
                0.0f,
                cor_apagado
            );
        }
    }
    // cria texto com nível e escore do jogador
    char texto[100];
    sprintf(texto, "Nivel: %d   Escore: %d", nivel, j->pontuacao);
    DrawText(texto, 230, 20, 25, WHITE);
}

// Carrega inimigos do mapa, armazena no vetor e zera o local no mapa
void CarregaInimigos(Inimigo inimigos[],int *qtdinimigos,Mapa *m){
    int i,j;

     *qtdinimigos = 0; // zera o contador de inimigos
    for(i=0; i < LINHAS; i++){
        for(j=0; j < COLUNAS; j++){
            if(m->matriz[i][j] == 'M'){
                inimigos[*qtdinimigos].x = j * 50;
                inimigos[*qtdinimigos].y = i * 50 + ALTURA_BARRA_STATUS;
                inimigos[*qtdinimigos].ativo = 1; // ativo
                inimigos[*qtdinimigos].direcao = rand() % 4;  // uma direção aleatória
                inimigos[*qtdinimigos].pontuacao = rand() % 101; // pontuação entre 0 e 100
                (*qtdinimigos)++;

                m->matriz[i][j] = ' ';  // apaga 'M' para não desenhar duplo
            }
        }
    }
}

//Desenha todos os inimigos ativos usando o sprite da direção correta
void DesenhaInimigos(Inimigo inimigos[], int quantidade,Texture2D norte, Texture2D sul,
            Texture2D leste, Texture2D oeste) {

    Texture2D sprite;
    int x,y,i;

    for (i = 0; i < quantidade; i++) {
        if (inimigos[i].ativo == 1) { // só desenha se estiver ativo
            x = inimigos[i].x;
            y = inimigos[i].y;

            // escolhe sprite de acordo com a direção
            if (inimigos[i].direcao == NORTE)
                sprite = norte;
            else if (inimigos[i].direcao == SUL)
                sprite = sul;
            else if (inimigos[i].direcao == LESTE)
                sprite = leste;
            else
                sprite = oeste;

            DrawTexturePro(sprite,
                           (Rectangle){0, 0, sprite.width, sprite.height},
                           (Rectangle){x, y, 50, 50},
                           (Vector2){0, 0},
                           0.0f,
                           WHITE);
        }
    }
}

// verifica se o inimigo pode se mover para a nova posição sem sair da tela ou colidir com paredes
int PodemoverInimigo(Inimigo *i, Mapa *m){
    int novo_x = i->x;
    int novo_y = i->y;


    // Verifica limites da tela para o inimigo (50x50)
    if (novo_x < 0 || novo_x + 50 > LARGURA) return 0;
    if (novo_y < ALTURA_BARRA_STATUS || novo_y + 50 > ALTURA) return 0;

    // verifica colisão no mapa
    return PodeMoverRetangulo(m, novo_x, novo_y, 50, 50);
    }



//Movimenta os inimigos pelo mapa, controla paradas aleatórias e troca de direção
void MovimentaInimigos(Inimigo inimigos[],int quantidade,Mapa *m){
    int i;
    int passo = CAMINHANDO ;  // pixels que o inimigo anda por frame
    int nox;
    int noy;

    for (i = 0; i < quantidade; i++) {
        if (inimigos[i].ativo == 1) {
            if (inimigos[i].parado == 1) { // inimigo está parado
                inimigos[i].tempoParado++; // incrementa tempo parado

                if (inimigos[i].tempoParado >= 120) {
                    inimigos[i].parado = 0;              // volta a andar
                    inimigos[i].tempoParado = 0;         // zera o contador
                    inimigos[i].direcao = rand() % 4;    // escolhe nova direção
                }
            continue;  // pula o resto e vai pro próximo inimigo
        }
            if (rand() % 200 == 0) {  // chance de parar aleatoria
                inimigos[i].parado = 1;
                inimigos[i].tempoParado = 0;
                continue;
            }

            nox = inimigos[i].x;
            noy = inimigos[i].y;

            // Move de acordo com a direção, mas só 2 pixels por frame
            if (inimigos[i].direcao == NORTE)
                noy -= passo;
            else if (inimigos[i].direcao == SUL)
                noy += passo;
            else if (inimigos[i].direcao == LESTE)
                nox += passo;
            else if (inimigos[i].direcao == OESTE)
                nox -= passo;

            // Verifica se pode mover, atualiza posição
            Inimigo temp = inimigos[i];
            temp.x = nox;
            temp.y = noy;

            if (PodemoverInimigo(&temp, m)) {
                inimigos[i].x = nox;
                inimigos[i].y = noy;
            } else {
                // se não pode mover, escolhe uma nova direção aleatória
                inimigos[i].direcao = rand() % 4;
            }

        }
    }
}

// Função que controla o ataque do jogador, incluindo início e duração
bool ataque(Jogador *j, Inimigo inimigos[], int quantidade, Rectangle *ataque_area) {

   // j->ataqueAtivo: indica se o ataque está acontecendo (ligado ou desligado).
   // j->tempoAtaque: tempo restante que o ataque fica ativo, em segundos.
    int i;

    // Se jogador apertou espaço, tem fruta e não está atacando já, inicia o ataque
    if (IsKeyPressed(KEY_SPACE) && j->FrutaAtiva == 1 && !j->ataqueAtivo) {
        j->ataqueAtivo = 1; //começa o ataque
        j->tempoAtaque = 1.0f;  // duração do ataque em segundos (1 segundo)

        // Define área do ataque conforme direção
        if (j->direcao == NORTE) {
            ataque_area->x = j->x;
            ataque_area->y = j->y - 50;
        } else if (j->direcao == SUL) {
            ataque_area->x = j->x;
            ataque_area->y = j->y + 50;
        } else if (j->direcao == LESTE) {
            ataque_area->x = j->x + 50;
            ataque_area->y = j->y;
        } else if (j->direcao == OESTE) {
            ataque_area->x = j->x - 50;
            ataque_area->y = j->y;
        }
        ataque_area->width = 50;    // largura do retângulo do ataque
        ataque_area->height = 50;   // altura do retângulo do ataque
    }

    // Se o ataque está ativo, atualiza o tempo restante
    if (j->ataqueAtivo) {
        j->tempoAtaque -= GetFrameTime(); // diminui o tempo do ataque (retorna o tempo de um frame)

        // Se acabou o tempo do ataque, desativa
        if (j->tempoAtaque <= 0) {
            j->tempoAtaque = 0;
            j->ataqueAtivo = 0; // desativa o ataque
            *ataque_area = (Rectangle){0, 0, 0, 0}; // // zera a área para não causar mais dano
        } else {
            // Atualiza área do ataque para continuar ativa no tempo todo
            if (j->direcao == NORTE) {
                ataque_area->x = j->x;
                ataque_area->y = j->y - 50;
            } else if (j->direcao == SUL) {
                ataque_area->x = j->x;
                ataque_area->y = j->y + 50;
            } else if (j->direcao == LESTE) {
                ataque_area->x = j->x + 50;
                ataque_area->y = j->y;
            } else if (j->direcao == OESTE) {
                ataque_area->x = j->x - 50;
                ataque_area->y = j->y;
            }
            ataque_area->width = 50;
            ataque_area->height = 50;

            // Verifica colisão com inimigos enquanto ataque estiver ativo
            for (i = 0; i < quantidade; i++) {
                if (inimigos[i].ativo == 1) {
                    Rectangle inimigo_rec = {inimigos[i].x, inimigos[i].y, 50, 50};
                    if (CheckCollisionRecs(*ataque_area, inimigo_rec)) {
                        inimigos[i].ativo = 0; // Desativa inimigo atingido
                        j->pontuacao += 10;    // Aumenta pontuação
                    }
                }
            }
        }
        return true; //ataque está ativo
    }

    // Se não está atacando, zera a área para evitar colisões falsas
    *ataque_area = (Rectangle){0, 0, 0, 0};
    return false;
}

//Verifica se o jogador colidiu com algum inimigo e aplica dano se não estiver invulnerável
void verificadano(Jogador *jogador, Inimigo inimigos[], int quantidade){

    // se o jogador está invulnerável, não verifica dano
    if (jogador->tempoInvulneravel > 0) {
        return;
    }

    Rectangle retJogador = { jogador->x, jogador->y, 50, 50 };
    bool danoAplicado = false; //controla se já tomou dano

    for (int i = 0; i < quantidade; i++) {
        if (!inimigos[i].ativo){
            continue; // pula inimigos desativados
        }
        //área do inimigo
        Rectangle retInimigo = {inimigos[i].x,inimigos[i].y,50,50};

        // verifica colisão e se ainda não tomou dano nessa verificação
            if (!danoAplicado && CheckCollisionRecs(retJogador, retInimigo)) {
                jogador->vidas--;                  // Perde 1 vida
                jogador->tempoInvulneravel = 2.0f; // Ativa invulnerabilidade por 2 segundos e efeito dano
                danoAplicado = true;               // Marca que já tomou dano
                jogador->pontuacao -= 50;
                if (jogador->pontuacao < 0) {
                    jogador->pontuacao = 0;  // impede pontuação negativa
                }
            }
        }
    }

// Desenha o menu na tela e permite navegar com as teclas do teclado
int Menu(int *opcao_atual,Texture2D fundo_menu){
    int i=0;
    int num_opcoes = 3;
    Color cor;

    DrawTexture(fundo_menu, 0, 0, WHITE);
    DrawText("MENU PRINCIPAL", 300, 200, 70, WHITE); // título do menu
    const char* opcoes[] = {"Iniciar Jogo", "Ranking", "Sair"}; // opções disponíveis no menu

    // desenha as opções, destacando a selecionada
    for (i = 0; i < num_opcoes; i++) {
        if (i == *opcao_atual) {
            cor = YELLOW; // cor destacada para opção selecionada
        }else {
            cor = WHITE;
            }
    DrawText(opcoes[i], 500, 350 + i * 60, 30, cor);
    }

    // navegação para baixo
    if (IsKeyPressed(KEY_DOWN)) {
        (*opcao_atual)++;
        if (*opcao_atual >= num_opcoes)
            *opcao_atual = 0;  // volta para primeira opção
    }
    // navegação para cima
    if (IsKeyPressed(KEY_UP)) {
        (*opcao_atual)--;
        if (*opcao_atual < 0)
            *opcao_atual = num_opcoes - 1;  // volta para última opção
    }

    // Confirmar escolha
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        return *opcao_atual;  // retorna a opção escolhida
    }

    return -1;  // -1 indica que ainda não escolheu nada
}


// Verifica se todos os inimigos foram derrotados
// Retorna true se nenhum inimigo estiver ativo
bool todosInimigosDerrotados(Inimigo inimigos[], int quantidadeInimigos) {

    bool faseTerminou = true; // Assume que todos estão derrotados

    for (int i = 0; i < quantidadeInimigos; i++) {
        if (inimigos[i].ativo == 1) {
            faseTerminou = false; // Se encontrar um ativo, ainda não terminou
        }
    }
    return faseTerminou;
}

// Carrega o mapa, os itens e os inimigos da fase
void CarregarFase(int fase, Mapa *map, Item itens[], int *quantidadeItens, Inimigo inimigos[], int *quantidadeInimigos) {
    char nomeArquivo[20];
    sprintf(nomeArquivo, "mapa%02d.txt", fase); // exemplo: mapa01.txt, mapa02.txt, etc.

    CarregaMapa(map, nomeArquivo); // Lê o mapa da fase
    CarregaItens(itens, quantidadeItens, map); // Extrai itens do mapa
    CarregaInimigos(inimigos, quantidadeInimigos, map); // Extrai inimigos do mapa
}
// Limpa o buffer de teclas da Raylib (remove teclas pressionadas antigas)
void LimpaBufferRaylib() {
    int tecla;
    do {
        tecla = GetCharPressed(); // Lê e descarta teclas pressionadas
    } while (tecla != 0); // Repete até esvaziar o buffer
}

// Permite que o jogador digite seu nome na tela, mostrando visualmente o texto e o cursor
void DigitaNome(char nome[], int max_tamanho, int *pos) {
    int tecla = GetCharPressed();

    // Verifica se o jogador apertou BACKSPACE (apagar caractere)
    if (IsKeyPressed(KEY_BACKSPACE)) {
        if (*pos > 0) {
            (*pos)--; // Volta uma posição
            nome[*pos] = '\0'; // Apaga o último caractere
        }
    }
    // Lê as teclas digitadas válidas (letras, números, símbolos) até GetCharPressed() retornar 0
    while (tecla > 0) {
        if (tecla >= 32 && tecla <= 126) {  // letras, números, símbolos
            if (*pos < max_tamanho - 1) {
                nome[*pos] = (char)tecla; // Adiciona caractere
                (*pos)++;
                nome[*pos] = '\0'; // Marca o fim da string
            }
        }
        tecla = GetCharPressed(); // Lê próxima tecla (se houver)
    }

    // Desenha a interface de digitação do nome
    DrawText("Digite seu nick (ENTER para confirmar):", 300, 200, 30, WHITE);
    DrawRectangle(350, 260, 480, 50, WHITE);           // Fundo branco da caixa
    DrawRectangleLines(350, 260, 480, 50, BLACK);      // Borda preta da caixa
    DrawText(nome, 360, 270, 30, BLACK);               // Nome dentro da caixa

    // Cursor piscante (_)
    if (((int)(GetTime() * 2)) % 2 == 0) {
        DrawText("_", 360 + MeasureText(nome, 30), 270, 30, BLACK);
    }
}

// Carrega o ranking do arquivo "ranking.bin". Se o arquivo não existir, cria um ranking zerado.
void carregar_ranking(TIPO_SCORE ranking[], int tamanho) {
    int i;
    FILE *arq = NULL;

    arq = fopen("ranking.bin","rb"); // Tenta abrir para leitura binária
    if(!arq){
    // arquivo não existe, inicializa o ranking zerado
        for (i = 0; i < JOGADORES; i++) {
            strcpy(ranking[i].nome, "?????");
            ranking[i].score = 0;
            }
        // Agora cria o arquivo e salva esse ranking zerado
        arq = fopen("ranking.bin", "wb");  // Abre para escrita (cria o arquivo)
        if (arq) {
            fwrite(ranking, sizeof(TIPO_SCORE), tamanho, arq);  // Salva o ranking zerado no arquivo
            fclose(arq);
         } else{
            printf("Erro ao criar o arquivo ranking.bin\n");
            }
    } else {
        // Arquivo existe → lê os dados para o vetor ranking
        fread(ranking, sizeof(TIPO_SCORE), tamanho, arq);
        fclose(arq);
    }
}


// Função que ordena o ranking do maior score para o menor (Bubble Sort)
void OrdenarRanking(TIPO_SCORE ranking[], int tamanho) {
    int i, j;

    for (i = 0; i < tamanho - 1; i++) {
        for (j = 0; j < tamanho - i - 1; j++) {
            // Se o score atual for menor que o próximo, troca de posição
            if (ranking[j].score < ranking[j + 1].score) {
                TIPO_SCORE temp = ranking[j];
                ranking[j] = ranking[j + 1];
                ranking[j + 1] = temp;
            }
        }
    }
}

// Tenta inserir um novo score no ranking se for maior que algum existente
void inserirNoRanking(TIPO_SCORE ranking[], int tamanho, TIPO_SCORE novoJogador) {
    bool inserido = false;

    for (int i = 0; i < tamanho; i++) {
        if (!inserido && novoJogador.score > ranking[i].score) {
            // Desloca para a direita para abrir espaço
            for (int j = tamanho - 1; j > i; j--) {
                ranking[j] = ranking[j - 1];
            }
            ranking[i] = novoJogador; // Insere o novo jogador na posição correta
            inserido = true;         // Marca que já inseriu para não inserir novamente
        }
    }
    // Se não for maior que ninguém, não entra no ranking (ranking mantém os mesmos valores)
}

// Salva o vetor ranking no arquivo "ranking.bin" para persistência dos dados
void salvarRankingEmArquivo(TIPO_SCORE ranking[], int tamanho) {
    FILE *arquivo = NULL;
    arquivo = fopen("ranking.bin", "wb"); // Abre arquivo para escrita binária
    if (!arquivo) {
        printf("Erro ao abrir o arquivo para salvar ranking.\n");
        return;
    }
    fwrite(ranking, sizeof(TIPO_SCORE), tamanho, arquivo); // Escreve todos os registros
    fclose(arquivo); // Fecha arquivo após salvar
}

// Cria um novo registro com nome e pontuação, insere no ranking,
// ordena e salva o ranking atualizado no arquivo
void salvarPontuacaoAtual(char nome[], int pontuacao, TIPO_SCORE ranking[], int tamanho) {
    TIPO_SCORE novo;
    strncpy(novo.nome, nome, TAMANHO - 1); // Copia nome
    novo.nome[TAMANHO - 1] = '\0'; //terminação da string
    novo.score = pontuacao;

    inserirNoRanking(ranking, tamanho, novo); // Tenta inserir novo jogador no ranking
    OrdenarRanking(ranking, tamanho); // Ordena ranking do maior para o menor score
    salvarRankingEmArquivo(ranking, tamanho); // Salva ranking atualizado no arquivo
}

// Atualiza o tempo do ataque, desativa se acabar, e desenha o sprite do ataque na área correta
void AtualizaEDesenhaAtaque(Jogador *j, Rectangle *areaAtaque,Texture2D ataque_norte, Texture2D ataque_sul,Texture2D ataque_leste, Texture2D ataque_oeste) {
    if (j->ataqueAtivo) {
        // Diminui o tempo de ataque conforme o tempo real de frame
        j->tempoAtaque -= GetFrameTime();

        // Se tempo acabar, desativa o ataque e zera a área para não causar colisão
        if (j->tempoAtaque <= 0) {
            j->tempoAtaque = 0;
            j->ataqueAtivo = 0;
            *areaAtaque = (Rectangle){0, 0, 0, 0};
            return; // Para de desenhar o ataque
        }

        // Escolhe o sprite correto baseado na direção do jogador
        Texture2D sprite_ataque;
        if (j->direcao == NORTE) {
            sprite_ataque = ataque_norte;
        } else if (j->direcao == SUL) {
            sprite_ataque = ataque_sul;
        } else if (j->direcao == LESTE) {
            sprite_ataque = ataque_leste;
        } else { // OESTE
            sprite_ataque = ataque_oeste;
        }
        // Desenha o sprite centralizado na área do ataque
        DrawTexture(sprite_ataque,
                    (int)(areaAtaque->x + areaAtaque->width / 2 - sprite_ataque.width / 2),
                    (int)(areaAtaque->y + areaAtaque->height / 2 - sprite_ataque.height / 2),
                    WHITE);
    }
}

// Função para desenhar uma textura redimensionada para cobrir toda a janela
void DesenhaFundo(Texture2D textura, int larguraJanela, int alturaJanela) {
    Rectangle sourceRec = { 0, 0, (float)textura.width, (float)textura.height }; // Área da imagem original
    Rectangle destRec = { 0, 0, (float)larguraJanela, (float)alturaJanela };      // Área da janela (destino)
    Vector2 origin = { 0, 0 };                                                   // Origem da rotação (zero)
    float rotation = 0.0f;                                                       // Sem rotação

    DrawTexturePro(textura, sourceRec, destRec, origin, rotation, WHITE);        // Desenha redimensionado
}
// centraliza horizontalmente na tela
void DrawTextCentralizado(const char *texto, int y, int tamanhoFonte, Color cor) {
    int larguraTexto = MeasureText(texto, tamanhoFonte);
    int x = (LARGURA - larguraTexto) / 2;
    DrawText(texto, x, y, tamanhoFonte, cor);
}

// Passa ponteiros para as músicas para a função tocar música
void TocaMusica(Estado_jogo estado, Music *som_menu, Music *musica_jogo) {
    if (estado == MENU_INICIAL || estado == DIGITANDO_NOME || estado == RANKING) {
        // Usa * para desreferenciar os ponteiros nas funções que esperam Music, não ponteiro
        if (GetMusicTimePlayed(*som_menu) == 0.0f) {
            StopMusicStream(*musica_jogo);
            PlayMusicStream(*som_menu);
            SetMusicVolume(*som_menu, 0.5f);
        }
        UpdateMusicStream(*som_menu);
    } else if (estado == JOGANDO || estado == DERROTA || estado == VITORIA) {
        // Corrigi um parêntese extra aqui
        if (GetMusicTimePlayed(*musica_jogo) == 0.0f) {
            StopMusicStream(*som_menu);
            PlayMusicStream(*musica_jogo);
            SetMusicVolume(*musica_jogo, 0.5f);
        }
        UpdateMusicStream(*musica_jogo);
    }
}

// FUNÇÃO PRINCIPAL
int main(){
    // Inicialização da janela do jogo
    InitWindow(LARGURA, ALTURA, "One Piece fight"); // Cria a janela com largura, altura e título
    InitAudioDevice();  //Inicializa o sistema de som da Raylib
    SetExitKey(0);                                 // Desativa tecla padrão de sair (ESC)
    SetTargetFPS(FPS);                             // Define o FPS (frames por segundo) do jogo

    // Carregamento das texturas (sprites) usadas no jogo
    Texture2D img_coracao = LoadTexture("sprites/coracao.png");        // Textura do coração,barra status (vida)
    Texture2D jnorte = LoadTexture("sprites/jogador-norte.png");      // Jogador olhando para norte
    Texture2D jsul = LoadTexture("sprites/jogador-sul.png");          // Jogador olhando para sul
    Texture2D jleste = LoadTexture("sprites/jogador-leste.png");      // Jogador olhando para leste
    Texture2D joeste = LoadTexture("sprites/jogador-oeste.png");      // Jogador olhando para oeste
    Texture2D schao = LoadTexture("sprites/chao.png");                // Textura do chão
    Texture2D spedra = LoadTexture("sprites/parede.png");             // Textura da parede
    Texture2D inorte = LoadTexture("sprites/inimigo-norte.png");      // Inimigo olhando para norte
    Texture2D isul = LoadTexture("sprites/inimigo-sul.png");          // Inimigo olhando para sul
    Texture2D ileste = LoadTexture("sprites/inimigo-leste.png");      // Inimigo olhando para leste
    Texture2D ioeste = LoadTexture("sprites/inimigo-oeste.png");      // Inimigo olhando para oeste
    Texture2D sprite_fruta = LoadTexture("sprites/fruta.png");        // textura da fruta
    Texture2D sprite_vida = LoadTexture("sprites/vida.png");          //textura da vida dentro do mapa de jogo
    Texture2D ataque_norte = LoadTexture("sprites/ataque-norte.png"); //textura do ataque norte
    Texture2D ataque_sul   = LoadTexture("sprites/ataque-sul.png");   //textura do ataque sul
    Texture2D ataque_leste = LoadTexture("sprites/ataque-leste.png"); //textura do ataque leste
    Texture2D ataque_oeste = LoadTexture("sprites/ataque-oeste.png"); //textura do ataque oeste
    Texture2D fundo_menu = LoadTexture("sprites/fundo_menu.png"); //textura menu
    Texture2D sprite_dano = LoadTexture("sprites/dano.png"); //textura para dano
    Texture2D fundo_vitoria = LoadTexture("sprites/fundo_vitoria.png"); //textura vitoria
    Texture2D fundo_ranking = LoadTexture("sprites/fundo_ranking.png");  // fundo para o ranking
    Texture2D fundo_derrota = LoadTexture("sprites/fundo_derrota.png"); //textura derrota
    Texture2D sprite_pausa = LoadTexture("sprites/sprite_pausa.png"); // textura do pause

    Music som_menu = LoadMusicStream("sons/menu.wav");
    Music musica_jogo = LoadMusicStream("sons/jogo.wav");
    Sound som_ataque = LoadSound("sons/ataque.wav");

    // Pré-carrega som ataque para evitar delay no primeiro toque
    PlaySound(som_ataque);
    StopSound(som_ataque);


    // Variáveis para controlar estado do jogo e dados do jogador

    int faseAtual = 1;                // Fase atual do jogo
    Mapa map;                         // Mapa carregado da fase
    Item itens[MAX_ITENS];            // Vetor para armazenar os itens da fase
    int quantidadeItens = 0;          // Quantidade de itens no mapa
    Inimigo inimigos[MAX_INIMIGOS];   // Vetor para armazenar inimigos
    int quantidadeInimigos = 0;       // Quantidade de inimigos no mapa
    Rectangle areaAtaque;             // Área onde o jogador ataca
    bool atacou = false;                     // Flag para indicar se o jogador atacou
    Jogador luffy;                   // Estrutura com dados do jogador
    int nivel = 1;                  // Nível do jogador
    Estado_jogo estadoatual = MENU_INICIAL;  // Estado inicial do jogo (menu principal)
    int opcao_atual = 0;            // Opção selecionada no menu
    char nome[TAMANHO] = {0};       // Nome digitado pelo jogador (string inicializada vazia)
    int pos = 0;                    // Posição atual para digitação do nome
    bool nomeFinalizado = false;    // Flag para indicar se o jogador terminou de digitar o nome
    Texture2D sprite_ataque = {0}; // Variável para guardar o sprite atual do ataque (começa vazia)
    bool som_tocado = false;
    bool som_menu_tocado = false;



    // Inicializa a posição, vida e estado inicial do jogador

    luffy.x = LARGURA / 2;      // Começa no meio da tela horizontalmente
    luffy.y = ALTURA / 2;       // Começa no meio da tela verticalmente
    luffy.vidas = 3;            // Começa com 3 vidas
    luffy.pontuacao = 0;        // Pontuação inicial zero
    luffy.FrutaAtiva = 0;       // Jogador começa sem fruta
    luffy.temFruta = 0;         // Jogador não tem fruta no inventário ainda
    luffy.tempoInvulneravel = 0;// Sem invulnerabilidade no começo
    luffy.ataqueAtivo = 0;
    luffy.tempoAtaque = 0.0f;

    // Carrega mapa, itens e inimigos da fase atual
    CarregarFase(faseAtual, &map, itens, &quantidadeItens, inimigos, &quantidadeInimigos);

    // Atualiza a posição do jogador conforme o mapa carregado
    PosicaoJogador(&map, &luffy);


     // ======= INÍCIO DO RANKING =======
    TIPO_SCORE ranking[JOGADORES];  // <-- vetor que armazena o ranking

    // Carrega o ranking do arquivo para o vetor 'ranking'
    carregar_ranking(ranking, JOGADORES);

    // Ordena o ranking para garantir que esteja em ordem decrescente
    OrdenarRanking(ranking, JOGADORES);

    // ======= FIM DO RANKING =======


    while(!WindowShouldClose()){
        TocaMusica(estadoatual, &som_menu, &musica_jogo);
        BeginDrawing();             // Comando que indica o início de geração de um quadro.
        ClearBackground(RAYWHITE);  // Cria um "buffer", serve para não deixar resquícios do frame anterior na tela.

        switch (estadoatual) {

            case MENU_INICIAL:
                DesenhaFundo(fundo_menu, LARGURA, ALTURA);
                int opcao = Menu(&opcao_atual, fundo_menu);  // desenha o menu e pega a opção selecionada

                if (opcao != -1) {  // se o jogador confirmou alguma opção
                    if (opcao == 0) {  // Iniciar Jogo
                        estadoatual = DIGITANDO_NOME; // muda para tela de digitar nome
                        pos = 0;
                        nome[0] = '\0'; // zera o nome para recomeçar
                        LimpaBufferRaylib(); // limpa buffer de teclas pendentes
                    }else if (opcao == 1) {  // Ranking
                        estadoatual = RANKING;
                    }else if (opcao == 2) {  // Sair
                        CloseWindow();
                        return 0;
                    }
                }
            break;

            case DIGITANDO_NOME:
                DesenhaFundo(fundo_menu, LARGURA, ALTURA);
                DigitaNome(nome, TAMANHO, &pos);  // chama a função que atualiza o nome com a digitação

                if (IsKeyPressed(KEY_ENTER)) {  // se o jogador apertar ENTER

                // RESETA OS DADOS DO JOGADOR AQUI ANTES DE COMEÇAR O JOGO
                    luffy.x = LARGURA / 2;
                    luffy.y = ALTURA / 2;
                    luffy.vidas = 3;
                    luffy.pontuacao = 0;
                    luffy.FrutaAtiva = 0;
                    luffy.temFruta = 0;
                    luffy.tempoInvulneravel = 0;
                    luffy.ataqueAtivo = 0;
                    luffy.tempoAtaque = 0.0f;

                    // recarrega o mapa e posição do jogador
                    faseAtual = 1; // reinicia fase
                    CarregarFase(faseAtual, &map, itens, &quantidadeItens, inimigos, &quantidadeInimigos);
                    PosicaoJogador(&map, &luffy);
                    estadoatual = JOGANDO;
                    }
            break;

            case JOGANDO:
                Movimenta_jogador(&luffy, &map); // atualiza a posição
                MovimentaInimigos(inimigos, quantidadeInimigos, &map); // Move os inimigos
                verificadano(&luffy, inimigos, quantidadeInimigos);    // Verifica se jogador tomou dano

                if (luffy.vidas <= 0) {                        // Se vidas zeradas
                    estadoatual = DERROTA;                     // Tela de derrota
                }

                Item_pego(&luffy, itens, quantidadeItens); // Verifica se o jogador pegou algum item

                if (todosInimigosDerrotados(inimigos, quantidadeInimigos)){ // Se derrotou todos inimigos da fase
                    if (faseAtual >= 1) {
                        luffy.pontuacao *= 2;  // dobra pontos só se passou da fase 1
                }
                    faseAtual++;                                            // Avança para a próxima fase
                    if (faseAtual > TOTAL_FASES) {
                        estadoatual = VITORIA;                              // Se passou da última fase, ganhou o jogo
                    } else {
                        CarregarFase(faseAtual, &map, itens, &quantidadeItens, inimigos, &quantidadeInimigos); // Carrega nova fase
                        PosicaoJogador(&map, &luffy); // Posiciona o jogador no novo mapa
                        luffy.temFruta = 0; // Reseta fruta
                        luffy.FrutaAtiva = 0;
                        nivel++;  // Aumenta nível
                    }
                }

               // chama a função de ataque, que atualiza areaAtaque e define se atacou
                atacou = ataque(&luffy, inimigos, quantidadeInimigos, &areaAtaque);
                // Se ataque foi iniciado agora, toca o som só uma vez
                if (atacou && luffy.ataqueAtivo && !som_tocado) {
                    PlaySound(som_ataque);
                    som_tocado = true;
                }

                // Se o ataque acabou, libera para tocar de novo
                if (!luffy.ataqueAtivo) {
                    som_tocado = false;
                }

                Desenha_Mapa(&map, schao, spedra);
                DesenhaItens(itens, quantidadeItens, sprite_fruta, sprite_vida);
                DesenhaInimigos(inimigos, quantidadeInimigos, inorte, isul, ileste, ioeste);
                // Desenha o jogador conforme o estado:
                // Prioridade: Ataque > Dano > Normal
                if (luffy.ataqueAtivo) {
                // Não desenha o sprite do jogador normal nem de dano
                // O sprite do ataque é desenhado pela função AtualizaEDesenhaAtaque
            } else if (luffy.tempoInvulneravel > 0) {
                Desenha_jogador(&luffy, jnorte, jsul, jleste, joeste, sprite_dano);
            } else {
                Desenha_jogador(&luffy, jnorte, jsul, jleste, joeste, (Texture2D){0});
            }

                DesenhaBarraStatus(&luffy, nivel, img_coracao);
                AtualizaEDesenhaAtaque(&luffy, &areaAtaque, ataque_norte, ataque_sul, ataque_leste, ataque_oeste);

                if (luffy.tempoInvulneravel > 0) { // Atualiza o tempo de invulnerabilidade do jogador
                    luffy.tempoInvulneravel -= GetFrameTime();  // diminui o tempo da invulnerabilidade
                    if (luffy.tempoInvulneravel < 0) {
                        luffy.tempoInvulneravel = 0;  // garante que não fique negativo
                        }
                    }
                if (IsKeyPressed(KEY_ESCAPE)) { // Se apertar ESC, vai para o menu de pausa
                    estadoatual = MENU_PAUSA;
                }

            break;

            case VITORIA:
                DesenhaFundo(fundo_vitoria, LARGURA, ALTURA); // fundo vitória
                DrawTextCentralizado("ENCONTROU O ONE PIECE!", ALTURA / 2, 40, YELLOW);
                DrawTextCentralizado("Pressione ENTER para voltar ao menu", ALTURA / 2 + 50, 20, BLACK);


                if (IsKeyPressed(KEY_ENTER)) {
                    salvarPontuacaoAtual(nome, luffy.pontuacao, ranking, JOGADORES); // salva score no ranking
                    estadoatual = MENU_INICIAL; // volta para o menu inicial
                }
            break;

            case DERROTA:
                DesenhaFundo(fundo_derrota, LARGURA, ALTURA); // fundo derrota
                DrawTextCentralizado(" Não chore mas GAME OVER", ALTURA / 2, 40, RED);
                DrawTextCentralizado("Pressione ENTER para voltar ao menu", ALTURA / 2 + 50, 20, BLACK);

                if (IsKeyPressed(KEY_ENTER)) {
                    estadoatual = MENU_INICIAL; // volta para o menu inicial
                }
            break;

            case MENU_PAUSA:
                DesenhaFundo(sprite_pausa, LARGURA, ALTURA);
                DrawTextCentralizado("PAUSA", 100, 50, WHITE);
                DrawTextCentralizado("1. Continuar", 200, 30, WHITE);
                DrawTextCentralizado("2. Voltar ao menu", 250, 30, WHITE);

                 if (IsKeyPressed(KEY_ONE)) {
                    estadoatual = JOGANDO;  // volta ao jogo
                }else if (IsKeyPressed(KEY_TWO)) {
                    salvarPontuacaoAtual(nome, luffy.pontuacao, ranking, JOGADORES);
                    estadoatual = MENU_INICIAL;  // volta ao menu inicial
                }
            break;

            case RANKING:
                int i;
                char linha[100];
                DesenhaFundo(fundo_ranking, LARGURA, ALTURA);  // Desenha o fundo do ranking
                DrawTextCentralizado("Ranking Top 5", 50, 40, YELLOW);

                // Mostra cada jogador do ranking
                for (i = 0; i < JOGADORES; i++) {
                    sprintf(linha, "%d. %s - %d", i+1, ranking[i].nome, ranking[i].score);
                    DrawText(linha, LARGURA/2 - 100, 120 + i*40, 30, WHITE);
                    }
                DrawTextCentralizado("Pressione ENTER para voltar", ALTURA - 100, 20, GRAY);

                if (IsKeyPressed(KEY_ENTER)) {
                    estadoatual = MENU_INICIAL;
                    }
            break;
        }
        if (estadoatual != MENU_INICIAL) {
            som_menu_tocado = false;
            }

    EndDrawing();
}
    // Quando o jogo finalizar, libera a textura para evitar vazamento de memória
    UnloadTexture(img_coracao);
    UnloadTexture(jnorte);
    UnloadTexture(jsul);
    UnloadTexture(jleste);
    UnloadTexture(joeste);
    UnloadTexture(schao);
    UnloadTexture(spedra);
    UnloadTexture(inorte);
    UnloadTexture(isul);
    UnloadTexture(ileste);
    UnloadTexture(ioeste);
    UnloadTexture(sprite_fruta);
    UnloadTexture(sprite_vida);
    UnloadTexture(ataque_norte);
    UnloadTexture(ataque_sul);
    UnloadTexture(ataque_leste);
    UnloadTexture(ataque_oeste);
    UnloadTexture(fundo_menu);
    UnloadTexture(fundo_vitoria);
    UnloadTexture(fundo_derrota);
    UnloadTexture(fundo_ranking);
    UnloadTexture(sprite_pausa);
    UnloadSound(som_ataque);
    UnloadMusicStream(som_menu);




    CloseAudioDevice();        //Encerra o sistema de áudio

    CloseWindow(); // Fecha a janela e finaliza o uso da biblioteca raylib


    return 0;
}






























