#include    "Planta_Acida.h"
#include    "Projetil_Acido.h"
#include    "Jogador.h"

namespace {
    enum class FaseDash {
        PARADA,
        AVANCANDO,
        VOLTANDO
    };

    struct EstadoDash {
        FaseDash fase = FaseDash::PARADA;
        float xOrigem = 0.f;
        float yOrigem = 0.f;
        bool origemDefinida = false;
        float direcao = 0.f;
        int duracao = 0;
        int cooldown = 0;
    };

    std::map<const Planta_Acida*, EstadoDash> estadosDash;
}

Planta_Acida::Planta_Acida()
    : tempoRecarga(90), contadorTempo(0), pAcido(new Projetil_Acido())
{
    posX = 680.f;
    posY = 510.f;
    x = posX;
    y = posY;

    vidas = 20;
    danoContato = 3;
    pontosAoMorrer = 150;

    retangulo->setSize({47.f, 50.f});
    retangulo->setFillColor(sf::Color(30, 150, 45));
    carregarTextura("assets/Inimigos/Planta.png");
    retangulo->setPosition({x, y});

    estadosDash[this] = EstadoDash{};
}

Planta_Acida::~Planta_Acida()
{
    estadosDash.erase(this);
    delete pAcido;
    pAcido = nullptr;
}

void Planta_Acida::executar()
{
    if (!estaVivo() && pAcido->estaAtivo()) {
        pAcido->executar();
        return;
    }
    else if (!estaVivo()) {
        return;
    }

    pAcido->executar();

    // Sincroniza coordenadas caso a Fase tenha posicionado a planta após o construtor
    if (std::abs(x - posX) > 0.1f) {
        posX = x;
    }
    if (std::abs(y - posY) > 0.1f) {
        posY = y;
    }

    EstadoDash& dash = estadosDash[this];

    // Registra a posição inicial da planta na plataforma (apenas uma vez, quando parada)
    if (!dash.origemDefinida && dash.fase == FaseDash::PARADA) {
        dash.xOrigem = x;
        dash.yOrigem = y;
        dash.origemDefinida = true;
    }

    // Atualiza o tempo de espera até o próximo dash
    if (dash.fase == FaseDash::PARADA && dash.cooldown > 0) {
        --dash.cooldown;
    }

    // Gatilho do Dash
    if (dash.fase == FaseDash::PARADA && dash.cooldown == 0 && alvo != nullptr && retangulo != nullptr) {
        float distX = std::abs(alvo->getX() - x);
        float distY = std::abs(alvo->getY() - y);

        if (distX < 250.f && distY < 90.f) {
            dash.xOrigem = x; // Garante que voltará exatamente para onde estava
            dash.yOrigem = y;
            dash.fase = FaseDash::AVANCANDO;
            dash.duracao = 18; // Duração máxima do avanço (18 frames)

            const float centroPlanta = x + retangulo->getSize().x / 2.f;
            const float centroJogador = alvo->getX() + 20.f;
            dash.direcao = (centroJogador >= centroPlanta) ? 1.f : -1.f;
        }
    }

    mover();

    // Enquanto estiver avançando ou voltando, ela não atira ácido
    if (dash.fase != FaseDash::PARADA) {
        return;
    }

    // === LÓGICA DE TIRO NORMAL ===
    if (alvo == nullptr || pAcido->estaAtivo())
        return;

    ++contadorTempo;
    if (contadorTempo < tempoRecarga)
        return;

    const float centroPlanta = x + retangulo->getSize().x / 2.f;
    const float centroJogador = alvo->getX() + 20.f;
    const float direcao = (centroJogador >= centroPlanta) ? 1.f : -1.f;

    const float larguraProjetil = 14.f;
    const float inicioX = (direcao > 0.f) ? x + retangulo->getSize().x : x - larguraProjetil;
    const float inicioY = y + 20.f;

    pAcido->ativar(inicioX, inicioY, direcao);
    contadorTempo = 0;
}

void Planta_Acida::mover()
{
    EstadoDash& dash = estadosDash[this];

    if (dash.fase == FaseDash::PARADA) {
        return;
    }

    const float larguraPlanta = (retangulo != nullptr) ? retangulo->getSize().x : 47.f;
    const float limiteMaximoDeslocamento = 130.f;
    if (dash.fase == FaseDash::AVANCANDO) {
        // Se a gravidade puxou a planta para baixo (saiu da borda da plataforma), aborta e volta!
        if (y > dash.yOrigem + 2.f) {
            y = dash.yOrigem;
            posY = dash.yOrigem;
            dash.fase = FaseDash::VOLTANDO;
            return;
        }

        const float velocidadeDash = 8.5f;
        float proximoX = posX + (dash.direcao * velocidadeDash);

        // Verifica limites da arena e distância máxima da origem (borda da plataforma)
        bool bateuLimiteArena = (proximoX < 25.f) || (proximoX + larguraPlanta > 775.f);
        bool passouLimitePlataforma = std::abs(proximoX - dash.xOrigem) > limiteMaximoDeslocamento;

        if (bateuLimiteArena || passouLimitePlataforma) {
            dash.fase = FaseDash::VOLTANDO;
        } else {
            posX = proximoX;
            x = posX;
            --dash.duracao;

            if (dash.duracao <= 0) {
                dash.fase = FaseDash::VOLTANDO;
            }
        }
    }
    else if (dash.fase == FaseDash::VOLTANDO) {
        const float velocidadeRetorno = 4.5f; // Volta mais devagar que o dash
        float diferenca = dash.xOrigem - posX;

        if (std::abs(diferenca) <= velocidadeRetorno) {
            // Chegou na posição original
            posX = dash.xOrigem;
            posY = dash.yOrigem;
            x = posX;
            y = posY;
            dash.fase = FaseDash::PARADA;
            dash.cooldown = 180; // Espera 3 segundos (180 frames a 60 FPS) até o próximo dash
        } else {
            float dirRetorno = (diferenca > 0.f) ? 1.f : -1.f;
            posX += dirRetorno * velocidadeRetorno;
            posY = dash.yOrigem; // Mantém nivelada na plataforma
            x = posX;
            y = posY;
        }
    }

    if (retangulo != nullptr) {
        retangulo->setPosition({x, y});
    }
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
    if (pJogador != nullptr) {
        const float centroPlanta = x + retangulo->getSize().x / 2.f;
        const float centroJogador = pJogador->getX() + 20.f;
        float direcao = (centroJogador >= centroPlanta) ? 1.f : -1.f;

        pJogador->receberDano(danoContato);

        // Empurra mais forte apenas durante a investida (AVANCANDO)
        float forca = (estadosDash[this].fase == FaseDash::AVANCANDO) ? 4.5f : 2.f;
        pJogador->arremessar(direcao * forca);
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
