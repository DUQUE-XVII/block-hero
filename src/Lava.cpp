#include    "Lava.h"

Lava::Lava()
    : Dano(3)
{
    static sf::Texture texturaLava;
    static bool carregou = false;

    if (!carregou) {
        if (texturaLava.loadFromFile("assets/Obstaculos/Lava.jpg")) { // ajuste o caminho da sua pasta
            texturaLava.setRepeated(true);
            carregou = true;
        } else {
            std::cerr << "Erro ao carregar textura da Lava" << std::endl;
        }
    }

    retangulo->setSize({60.f, 12.f}); // mantenha o tamanho que você já usa

    if (carregou) {
        retangulo->setTexture(&texturaLava);
        retangulo->setFillColor(sf::Color::White); // evita tingir a imagem
    } else {
        retangulo->setFillColor(sf::Color::Red);
    }
    dano = true;
    srand(time(NULL));
}

Lava::~Lava(){
}

void Lava::executar(){
    Probabilidade = rand() %100;
}

void Lava::salvar(){

    salvarDataBuffer();
    sf::Vector2f tam = retangulo->getSize();
    Salvamento << " " << Dano << " " << tam.x << " " << tam.y;

}

void Lava::obstaculizar(Jogador* pJogador){
    // Só causa dano a cada 0.5 s de contato
    if (relogioDano.getElapsedTime().asSeconds() < 0.5f)
        return;

    relogioDano.restart();
    if(Probabilidade <5)
        pJogador->receberDano(Dano *2);
    else
        pJogador->receberDano(Dano);

     pJogador->quicar();
}


