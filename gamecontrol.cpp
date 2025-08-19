#include "gamecontrol.h"
#include "player.h"
#include "playhand.h"
#include <QRandomGenerator>
#include <QTimer>
#include <QDebug>

GameControl::GameControl(QObject* parent) : QObject(parent)
{

}


void GameControl::playerInit()
{
    // 对象实例化
    m_robotLeft = new Robot("机器人A", this);
    m_robotRight = new Robot("机器人B", this);
    m_user = new UserPlayer("我自己", this);

    // 头像的显示
    m_robotLeft->setDirection(Player::Left);
    m_robotRight->setDirection(Player::Right);
    m_user->setDirection(Player::Right);

    // 性别
    Player::Sex sex;
    sex = (Player::Sex)QRandomGenerator::global()->bounded(2);
    m_robotLeft->setSex((Player::Sex)(0));
    sex = (Player::Sex)QRandomGenerator::global()->bounded(2);
    m_robotRight->setSex((Player::Sex)(0));
    sex = (Player::Sex)QRandomGenerator::global()->bounded(2);
    m_user->setSex((Player::Sex)(0));

    // 出牌顺序
    // user
    m_user->setPrevPlayer(m_robotLeft);
    m_user->setNextPlayer(m_robotRight);

    // left robot
    m_robotLeft->setPrevPlayer(m_robotRight);
    m_robotLeft->setNextPlayer(m_user);

    // right robot
    m_robotRight->setPrevPlayer(m_user);
    m_robotRight->setNextPlayer(m_robotLeft);

    // 指定当前玩家
    m_curPlayer = m_user;

    // 处理玩家发射出的信号
    connect(m_user, &UserPlayer::notifyGrabLordBet, this, &GameControl::onGrabBet);
    connect(m_robotLeft, &UserPlayer::notifyGrabLordBet, this, &GameControl::onGrabBet);
    connect(m_robotRight, &UserPlayer::notifyGrabLordBet, this, &GameControl::onGrabBet);


    // 传递出牌玩家对象和玩家打出的牌
    connect(this, &GameControl::pendingInfo, m_robotLeft, &Robot::storePendingInfo);
    connect(this, &GameControl::pendingInfo, m_robotRight, &Robot::storePendingInfo);
    connect(this, &GameControl::pendingInfo, m_user, &Robot::storePendingInfo);

    // 处理玩家出牌
    connect(m_robotLeft, &Robot::notifyPlayHand, this, &GameControl::onPlayHand);
    connect(m_robotRight, &Robot::notifyPlayHand, this, &GameControl::onPlayHand);
    connect(m_user, &Robot::notifyPlayHand, this, &GameControl::onPlayHand);
}


Robot *GameControl::getLeftRobot()
{
    return m_robotLeft;
}

Robot *GameControl::getRightRobot()
{
    return m_robotRight;
}

UserPlayer *GameControl::getUserPlayer()
{
    return m_user;
}

void GameControl::setCurrentPlayer(Player *player)
{
    m_curPlayer = player;
}

Player *GameControl::getCurrentPlayer()
{
    return m_curPlayer;
}

Player *GameControl::getPendPlayer()
{
    return m_pendPlayer;
}

Cards GameControl::getPendCards()
{
    return m_pendCards;
}

void GameControl::initAllCards()
{
    m_allCards.clear();
    for(int p = Card::Card_Begin+1; p<Card::Card_SJ; ++p)
    {
        for(int s = Card::Suit_Begin+1; s<Card::Suit_End; ++s)
        {
            Card c((Card::CardPoint)p, (Card::CardSuit)s);
            m_allCards.add(c);
        }
    }
    m_allCards.add(Card(Card::Card_SJ, Card::Suit_Begin));
    m_allCards.add(Card(Card::Card_BJ, Card::Suit_Begin));
}

Card GameControl::takeOneCard()
{
#if 1
    // 测试飞机
    static bool flag = true;
    static Cards tmp;
    static Cards tmp2;
    if(flag)
    {
        Card c1(Card::Card_Q, Card::Club);
        Card c2(Card::Card_Q, Card::Diamond);
        Card c3(Card::Card_Q, Card::Heart);

        Card c4(Card::Card_K, Card::Club);
        Card c5(Card::Card_K, Card::Diamond);
        Card c6(Card::Card_K, Card::Heart);
        Card c7(Card::Card_K, Card::Spade);

        Card c8(Card::Card_A, Card::Spade);
        Card c9(Card::Card_A, Card::Diamond);
        Card c10(Card::Card_A, Card::Heart);
        Card c11(Card::Card_A, Card::Club);

        Card c12(Card::Card_BJ, Card::Suit_Begin);
        Card c13(Card::Card_SJ, Card::Suit_Begin);

        Card c14(Card::Card_2, Card::Club);
        Card c15(Card::Card_2, Card::Diamond);
        Card c16(Card::Card_2, Card::Heart);
        Card c17(Card::Card_2, Card::Spade);

        tmp << c1 << c2 << c3 << c4 << c5 << c6 << c7 << c8 << c9 << c10 << c11 << c12 << c13 << c14 << c15 << c16 << c17;
        m_allCards.remove(tmp);
//        m_allCards.remove(tmp2);
        flag = false;
    }

    if(getCurrentPlayer() == m_user && !tmp.isEmpty())
    {
//        if (tmp.cardCount() == 1) m_allCards.add(tmp2);
        return tmp.takeRandomCard();
    }
    else
    {
        return m_allCards.takeRandomCard();
    }
#else
    // not test code
    return m_allCards.takeRandomCard();
#endif
}

Cards GameControl::getSurplusCards()
{
    return m_allCards;
}

void GameControl::resetCardData()
{
    // 洗牌
    initAllCards();
    // 清空所有玩家的牌
    m_robotLeft->clearCards();
    m_robotLeft->clearPendCards();
    m_robotLeft->clearPendPlayer();
    m_robotRight->clearCards();
    m_robotRight->clearPendCards();
    m_robotRight->clearPendPlayer();
    m_user->clearCards();
    m_user->clearPendCards();
    m_user->clearPendPlayer();
    // 初始化出牌玩家和牌
    m_pendPlayer = nullptr;
    m_pendCards.clear();
}

void GameControl::startLordCard()
{
    m_curPlayer->prepareCallLord();
    emit playerStatusChanged(m_curPlayer, ThinkingForCallLord);
}

void GameControl::becomeLord(Player *player, int bet)
{
    m_curBet = bet;
    player->setRole(Player::Lord);
    player->getPrevPlayer()->setRole(Player::Farmer);
    player->getNextPlayer()->setRole(Player::Farmer);

    m_curPlayer = player;
    player->storeDispatchCard(m_allCards);

    QTimer::singleShot(1000, this, [=]()
    {
        emit gameStatusChanged(PlayingHand);
        emit playerStatusChanged(player, ThinkingForPlayHand);
        m_curPlayer->preparePlayHand();
    });
}

void GameControl::clearPlayerScore()
{
    m_robotLeft->setScore(0);
    m_robotRight->setScore(0);
    m_user->setScore(0);
}

int GameControl::getPlayerMaxBet()
{
    return m_betRecord.bet;
}

void GameControl::onGrabBet(Player *player, int bet)
{

    // 1.通知主界面玩家叫地主
    if (bet == 0 || m_betRecord.bet >= bet)
    {
        emit notifyGrabLordBet(player, 0, false);
    }
    else if (bet > 0 && m_betRecord.bet == 0)
    {
        emit notifyGrabLordBet(player, bet, true);
    }
    else
    {
        emit notifyGrabLordBet(player, bet, false);
    }
    qDebug() <<  "curent player name: " << player->getName() << ", 下注分数: "
              << bet<< ", m_betRecord.times: " << m_betRecord.times;

    // 2. 三分直接当地主
    if (bet == 3)
    {
        becomeLord(player, bet);
        m_betRecord.reset();
        return;
    }

    // 3. 小于三分
    if (m_betRecord.bet < bet)
    {
        m_betRecord.bet = bet;
        m_betRecord.player = player;
    }
    m_betRecord.times++;
    // 4. 每个玩家都抢过地主，结束抢地主状态
    if (m_betRecord.times == 3)
    {
        if (m_betRecord.bet == 0)
        {
            emit gameStatusChanged(DispatchCard);
        }
        else
        {
            becomeLord(m_betRecord.player, m_betRecord.bet);
        }
        m_betRecord.reset();
        return;
    }
    // 5. 下一位玩家抢地主
    m_curPlayer = player->getNextPlayer();
    // 6. 通知主界面
    emit playerStatusChanged(m_curPlayer, ThinkingForCallLord);
    // 7. 继续处理抢地主
    m_curPlayer->prepareCallLord();
}

void GameControl::onPlayHand(Player *player, Cards& card)
{
    // 1. 将玩家出牌的信号转发给主界面
    emit notifyPlayHand(player, card);
    // 2. 如果不是空牌, 给其他玩家发送信号, 保存出牌玩家对象和打出的牌
    if(!card.isEmpty())
    {
        m_pendCards = card;
        m_pendPlayer = player;
        emit pendingInfo(player, card);
    }
    // 如果有炸弹, 低分翻倍
    PlayHand::HandType type = PlayHand(card).getHandType();
    if(type == PlayHand::Hand_Bomb || type == PlayHand::Hand_Bomb_Jokers)
    {
        m_curBet = m_curBet * 2;
    }

    // 3. 如果玩家的牌出完了, 计算本局游戏的总分
    if(player->getCards().isEmpty())
    {
        Player* prev = player->getPrevPlayer();
        Player* next = player->getNextPlayer();
        if(player->getRole() == Player::Lord)
        {
            player->setScore(player->getScore() + 2 * m_curBet);
            prev->setScore(prev->getScore() - m_curBet);
            next->setScore(next->getScore() - m_curBet);
            player->setWin(true);
            prev->setWin(false);
            next->setWin(false);
        }
        else
        {
            player->setWin(true);
            player->setScore(player->getScore() + m_curBet);
            if(prev->getRole() == Player::Lord)
            {
                prev->setScore(prev->getScore() - 2 * m_curBet);
                next->setScore(next->getScore() + m_curBet);
                prev->setWin(false);
                next->setWin(true);
            }
            else
            {
                next->setScore(next->getScore() - 2 * m_curBet);
                prev->setScore(prev->getScore() + m_curBet);
                next->setWin(false);
                prev->setWin(true);
            }
        }
        emit playerStatusChanged(player, GameControl::Winning);
        return;
    }
    // 4. 牌没有出完, 下一个玩家继续出牌
    m_curPlayer = player->getNextPlayer();
    m_curPlayer->preparePlayHand();
    emit playerStatusChanged(m_curPlayer, GameControl::ThinkingForPlayHand);
}







