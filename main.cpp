#include <QApplication>
#include <QMainWindow>
#include <QPainter>
#include <QTimer>
#include <QKeyEvent>
#include <QSoundEffect>
#include <cmath>
#include <QRandomGenerator>
#include <QScreen>

struct Player {
    int x, y;
    int vx = 0, vy = 0;
    bool isGoalkeeper = false;
    bool isUser = false;
};

class AirHockeyWindow : public QMainWindow {
    Q_OBJECT
public:
    AirHockeyWindow(QWidget *parent = nullptr) : QMainWindow(parent) {
        showFullScreen();
        int w = QGuiApplication::primaryScreen()->geometry().width();
        int h = QGuiApplication::primaryScreen()->geometry().height();
        setFixedSize(w, h);
        int midY = height()/2;
        int third = width()/6;
        int sixth = width()/12;
        int goalieY = height()/2;
        int attacker1Y = height()/3;
        int attacker2Y = height()*2/3;
        // Jogadores do usuário (esquerda)
        userPlayers = {
            {sixth, goalieY, 0, 0, true, false}, // Goleiro (1º sexto)
            {third + sixth, attacker1Y, 0, 0, false, true}, // Atacante 1 (2º sexto)
            {third + sixth, attacker2Y, 0, 0, false, false} // Atacante 2 (2º sexto)
        };
        // Jogadores da IA (direita)
        aiPlayers = {
            {width()-sixth, goalieY, 0, 0, true, false}, // Goleiro (último sexto)
            {width()-third-sixth, attacker1Y, 0, 0, false, false}, // Atacante 1 (penúltimo sexto)
            {width()-third-sixth, attacker2Y, 0, 0, false, false} // Atacante 2 (penúltimo sexto)
        };
        controlledIdx = 1;
        puckX = width() / 2;
        puckY = height() / 2;
        puckVelX = -4;
        puckVelY = 4;
        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &AirHockeyWindow::gameLoop);
        timer->start(16);
        playerScore = 0;
        aiScore = 0;
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor(30, 144, 255));
        p.setPen(QPen(Qt::white, 3));
        p.drawLine(width()/2, 0, width()/2, height());
        p.drawEllipse(width()/2-60, height()/2-60, 120, 120);
        p.setBrush(Qt::white);
        p.drawRect(0, height()/2-50, 10, 100);
        p.drawRect(width()-10, height()/2-50, 10, 100);
        // Jogadores usuário
        for (int i=0; i<userPlayers.size(); ++i) {
            if (userPlayers[i].isGoalkeeper) p.setBrush(Qt::darkRed);
            else if (i==controlledIdx) p.setBrush(Qt::red);
            else p.setBrush(QColor(255,100,100));
            p.drawEllipse(userPlayers[i].x-malletRadius, userPlayers[i].y-malletRadius, malletRadius*2, malletRadius*2);
        }
        // Jogadores IA
        for (int i=0; i<aiPlayers.size(); ++i) {
            if (aiPlayers[i].isGoalkeeper) p.setBrush(Qt::darkGreen);
            else p.setBrush(QColor(100,255,100));
            p.drawEllipse(aiPlayers[i].x-malletRadius, aiPlayers[i].y-malletRadius, malletRadius*2, malletRadius*2);
        }
        // Disco
        p.setBrush(Qt::black);
        p.drawEllipse(puckX-puckRadius, puckY-puckRadius, puckRadius*2, puckRadius*2);
        // Placar
        p.setPen(Qt::white);
        QFont font = p.font();
        font.setPointSize(24);
        p.setFont(font);
        p.drawText(width()/2 - 60, 40, QString::number(playerScore));
        p.drawText(width()/2 + 40, 40, QString::number(aiScore));
    }
    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Up) moveUp = true;
        if (event->key() == Qt::Key_Down) moveDown = true;
        if (event->key() == Qt::Key_Left) moveLeft = true;
        if (event->key() == Qt::Key_Right) moveRight = true;
        if (event->key() == Qt::Key_Space) kick = true;
        if (event->key() == Qt::Key_Tab) controlledIdx = (controlledIdx==1?2:1); // alterna atacante
        if (event->key() == Qt::Key_R) randomizePuck();
    }
    void keyReleaseEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Up) moveUp = false;
        if (event->key() == Qt::Key_Down) moveDown = false;
        if (event->key() == Qt::Key_Left) moveLeft = false;
        if (event->key() == Qt::Key_Right) moveRight = false;
        if (event->key() == Qt::Key_Space) kick = false;
    }
private slots:
    void gameLoop() {
        int third = width()/6;
        // Movimento do jogador controlado (sem restrição de área)
        Player &ctrl = userPlayers[controlledIdx];
        if (moveUp && ctrl.y - malletRadius > 0) ctrl.y -= malletSpeed;
        if (moveDown && ctrl.y + malletRadius < height()) ctrl.y += malletSpeed;
        if (moveLeft && ctrl.x - malletRadius > 0) ctrl.x -= malletSpeed;
        if (moveRight && ctrl.x + malletRadius < width()) ctrl.x += malletSpeed;
        // Movimento do outro atacante (restrito à sua área)
        Player &other = userPlayers[controlledIdx==1?2:1];
        int otherMinX = third; int otherMaxX = third*2;
        if (other.y < puckY && other.y + malletRadius < height()) other.y += malletSpeed/2;
        if (other.y > puckY && other.y - malletRadius > 0) other.y -= malletSpeed/2;
        if (other.x < otherMaxX && other.x < puckX) other.x += malletSpeed/2;
        if (other.x > otherMinX && other.x > puckX) other.x -= malletSpeed/2;
        // Goleiro usuário (restrito ao 1º terço)
        Player &gk = userPlayers[0];
        int gkMinX = 0, gkMaxX = third;
        if (puckY < gk.y && gk.y - malletRadius > height()/2-60) gk.y -= malletSpeed/2;
        if (puckY > gk.y && gk.y + malletRadius < height()/2+60) gk.y += malletSpeed/2;
        if (gk.x < gkMaxX && gk.x < puckX) gk.x += malletSpeed/2;
        if (gk.x > gkMinX && gk.x > puckX) gk.x -= malletSpeed/2;
        // Movimento IA atacantes (restritos à área)
        for (int i=1; i<=2; ++i) {
            Player &ai = aiPlayers[i];
            int aiMinX = width()-third*2, aiMaxX = width()-third;
            if (ai.y < puckY && ai.y + malletRadius < height()) ai.y += malletSpeed/2 + QRandomGenerator::global()->bounded(2);
            if (ai.y > puckY && ai.y - malletRadius > 0) ai.y -= malletSpeed/2 + QRandomGenerator::global()->bounded(2);
            if (ai.x > aiMinX && ai.x > puckX) ai.x -= malletSpeed/2 + QRandomGenerator::global()->bounded(2);
            if (ai.x < aiMaxX && ai.x < puckX) ai.x += malletSpeed/2 + QRandomGenerator::global()->bounded(2);
        }
        // Goleiro IA (restrito ao 6º terço)
        Player &gkAI = aiPlayers[0];
        int gkAIMinX = width()-third, gkAIMaxX = width();
        if (puckY < gkAI.y && gkAI.y - malletRadius > height()/2-60) gkAI.y -= malletSpeed/2;
        if (puckY > gkAI.y && gkAI.y + malletRadius < height()/2+60) gkAI.y += malletSpeed/2;
        if (gkAI.x < gkAIMaxX && gkAI.x < puckX) gkAI.x += malletSpeed/2;
        if (gkAI.x > gkAIMinX && gkAI.x > puckX) gkAI.x -= malletSpeed/2;
        // Movimento do disco
        puckX += puckVelX;
        puckY += puckVelY;
        // Colisão com todos os jogadores
        for (auto &pl : userPlayers) checkCollision(pl, true);
        for (auto &pl : aiPlayers) checkCollision(pl, false);
        // Gol usuário
        if (puckX - puckRadius <= 10 && puckY > height()/2-50 && puckY < height()/2+50) {
            aiScore++;
            resetPuck();
        }
        // Gol IA
        if (puckX + puckRadius >= width()-10 && puckY > height()/2-50 && puckY < height()/2+50) {
            playerScore++;
            resetPuck();
        }
        // Rebote lateral
        if (puckX - puckRadius < 0 || puckX + puckRadius > width()) puckVelX = -puckVelX;
        if (puckY - puckRadius < 0 || puckY + puckRadius > height()) puckVelY = -puckVelY;
        update();
    }
    void checkCollision(Player &pl, bool isUser) {
        double d = dist(pl.x, pl.y, puckX, puckY);
        // Só permite chute se atacante estiver a pelo menos uma bola de distância do meio de campo
        int campoMeio = width()/2;
        bool podeChutar = true;
        if (!pl.isGoalkeeper) {
            if (isUser && pl.x > campoMeio - puckRadius*2) podeChutar = false;
            if (!isUser && pl.x < campoMeio + puckRadius*2) podeChutar = false;
        }
        if (d < malletRadius + puckRadius) {
            double angle = atan2(puckY - pl.y, puckX - pl.x);
            double force = (isUser && pl.isUser && kick && podeChutar) ? puckSpeed*2 : puckSpeed;
            puckVelX = cos(angle) * force;
            puckVelY = sin(angle) * force;
        }
    }
    double dist(int x1, int y1, int x2, int y2) {
        return std::sqrt((x1-x2)*(x1-x2)+(y1-y2)*(y1-y2));
    }
    void resetPuck() {
        puckX = width() / 2;
        puckY = height() / 2;
        puckVelX = (QRandomGenerator::global()->bounded(2)==0 ? -1 : 1) * puckSpeed;
        puckVelY = (QRandomGenerator::global()->bounded(2)==0 ? -1 : 1) * puckSpeed;
    }
    void randomizePuck() {
        // Define limites para não ficar em cima dos jogadores ou fora do campo
        int marginX = width()/8;
        int marginY = height()/8;
        puckX = QRandomGenerator::global()->bounded(marginX, width()-marginX);
        puckY = QRandomGenerator::global()->bounded(marginY, height()-marginY);
        puckVelX = (QRandomGenerator::global()->bounded(2)==0 ? -1 : 1) * puckSpeed;
        puckVelY = (QRandomGenerator::global()->bounded(2)==0 ? -1 : 1) * puckSpeed;
    }
private:
    QTimer *timer;
    QVector<Player> userPlayers;
    QVector<Player> aiPlayers;
    int controlledIdx; // atacante controlado
    int puckX, puckY;
    double puckVelX, puckVelY;
    int playerScore, aiScore;
    bool moveUp = false, moveDown = false, moveLeft = false, moveRight = false, kick = false;
    static constexpr int malletRadius = 28;
    static constexpr int malletSpeed = 7;
    static constexpr int puckRadius = 18;
    static constexpr int puckSpeed = 7;
};

#include "main.moc"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    AirHockeyWindow w;
    w.show();
    return a.exec();
}