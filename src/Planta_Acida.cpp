#include "Planta_Acida.h"
#include "Projetil_Acido.h"
#include "Jogador.h"

Planta_Acida::Planta_Acida()
    : tempoRecarga(90), contadorTempo(0), pAcido(new Projetil_Acido())

{
    // A planta fica apoiada no chão (que começa em y = 560).
    x = 680.f;
    y = 510.f;
    vidas = 20;
    danoContato = 3;
    pontosAoMorrer = 150;

    retangulo->setSize({47.f, 50.f});
    retangulo->setFillColor(sf::Color(30, 150, 45));
    carregarTextura("assets/Inimigos/Planta.png");
    retangulo->setPosition({x, y});
}

Planta_Acida::~Planta_Acida()
{
    delete pAcido;
    pAcido = nullptr;
}

#include "Planta_Acida.h"
#include <cmath>   // Necessário para std::abs
#include <iostream> // Necessário para stderr

void Planta_Acida::executar()
{
    if (!estaVivo() && pAcido->estaAtivo()){
        pAcido->executar();
        return;
    }
    else if(!estaVivo())
        return;

    pAcido->executar();

    // === INÍCIO DA LÓGICA DO MODO FÚRIA (Sem alterar o .h) ===
    static sf::Texture texturaNormal;
    static sf::Texture texturaFuria;
    static bool texturasCarregadas = false;
    static bool carregouNormal = false;
    static bool carregouFuria = false;

    if (!texturasCarregadas) {
        carregouNormal = texturaNormal.loadFromFile("assets/Inimigos/Planta.png"); // ajuste o caminho
        carregouFuria = texturaFuria.loadFromFile("assets/Inimigos/Planta_Furia.jpg");   // ajuste o caminho
        texturasCarregadas = true;
        if (!carregouNormal || !carregouFuria) {
             std::cerr << "Erro ao carregar texturas da Planta!" << std::endl;
        }
    }

    bool emFuria = false;

    // 1. Fúria por Dano Baixo (metade da vida ou menos)
    if (vidas <= 5.f) {
        emFuria = true;
    }

    // 2. Fúria por Proximidade (se o jogador estiver a menos de 250 pixels)
    // Assumindo que 'alvo' é o ponteiro do Jogador na classe base
    if (alvo != nullptr && retangulo != nullptr) {
        float distX = std::abs(alvo->getX() - x);
        float distY = std::abs(alvo->getY() - y);

        if (distX < 250.f && distY < 150.f) {
            emFuria = true;
        }
    }

    // Aplica os efeitos visuais e de velocidade
    if (emFuria) {
        tempoRecarga = 5; // Recarga rápida (aprox. 0.5s a 60 FPS)

    }
    else {
        tempoRecarga = 90; // Recarga normal

    }
    // === FIM DA LÓGICA DO MODO FÚRIA ===

    if (alvo == nullptr || pAcido->estaAtivo())
        return;

    ++contadorTempo;
    if (contadorTempo < tempoRecarga) // tempoRecarga agora muda dinamicamente
        return;

    // Compara os centros para decidir para qual lado atirar.
    const float centroPlanta = x + retangulo->getSize().x / 2.f;
    const float centroJogador = alvo->getX() + 20.f; // Ajuste conforme hitbox do seu jogador
    const float direcao = (centroJogador >= centroPlanta) ? 1.f : -1.f;

    const float larguraProjetil = 14.f;
    const float inicioX = (direcao > 0.f) ? x + retangulo->getSize().x : x - larguraProjetil;
    const float inicioY = y + 20.f; // Ajuste conforme necessário

    pAcido->ativar(inicioX, inicioY, direcao);
    contadorTempo = 0;
}

void Planta_Acida::mover()
{
    // Planta estacionária: o método existe para cumprir o contrato de Personagem.
}

void Planta_Acida::salvar()
{
    salvarDataBuffer();

    Salvamento << " " << vidas
               << " " << contadorTempo;

    pAcido->salvar();
    Salvamento << " " << pAcido->getDadosSalvos();
}

void Planta_Acida::danificar(Jogador* pJogador)
{
    if (pJogador != nullptr){

        const float centroPlanta = x + retangulo->getSize().x / 2.f;
        const float centroJogador = alvo->getX() + 20.f; // Ajuste conforme hitbox do seu jogador
        float direcao = (centroJogador >= centroPlanta) ? 1.f : -1.f;
        pJogador->receberDano(danoContato);
        pJogador->arremessar(direcao * 2.f);
    }
}
Projetil_Acido* Planta_Acida::getProjetil() const
{
    return pAcido;
}

void Planta_Acida::setEstado(int v, int cont)
{
    vidas = v;
    contadorTempo = cont;
}
