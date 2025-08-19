#ifndef STRATEGY_H
#define STRATEGY_H

#include "player.h"
#include "playhand.h"


class Strategy
{
public:
    Strategy(Player* player, const Cards& cards);

    // 1. 制定出牌策略
    Cards makeStrategy();
    // 2. 第一个出牌
    Cards firstPlay();
    // 3. 得到比指定牌型大的牌
    Cards getGreaterCards(PlayHand type);
    // 4. 出牌还是不出
    bool whetherToBeat(Cards& cs);

    // 5. 找出指定数量(count)的相同点(point)的牌
    Cards findSamePointCards(Card::CardPoint point, int count);
    // 6. 找出所有点数数量为count的牌 ==> 得到一个多张扑克牌数组
    QVector<Cards> findCardsByCount(int count);
    // 7. 根据点数范围找牌
    Cards getRangeCards(Card::CardPoint begin, Card::CardPoint end);
    // 8. 按牌型找牌，并且指定要找的牌是否要大过指定的牌型
    QVector<Cards> findCardType(PlayHand hand, bool beat);

    // 9. 从指定的Cards对象中挑选出满足条件的顺子
    void pickSeqSingles(QVector<QVector<Cards>> &allSeqRecord, QVector<Cards> &seqSingle, Cards& cards);
    // 10. 最优的顺子的集合的筛选函数
    QVector<Cards> pickOptimalSeqSingles();

private:
    using function = Cards (Strategy::*)(Card::CardPoint point);
    struct CardInfo
    {
        Card::CardPoint begin;
        Card::CardPoint end;
        int extra;
        bool beat;
        // 指定是顺子还是连对
        int number;
        // 基础顺子或者连对的牌数
        int base;
        function getSeq;
    };

    QVector<Cards> getCards(Card::CardPoint begin, int number);
    QVector<Cards> getTripleSingleOrPair(Card::CardPoint begin, PlayHand::HandType type);
    QVector<Cards> getPlane(Card::CardPoint begin);
    QVector<Cards> getPlane2SingleOr2Pair(Card::CardPoint begin, PlayHand::HandType type);
    QVector<Cards> getSeqPairOrSeqSingle(CardInfo &info);
    Cards getBaseSeqPair(Card::CardPoint point);
    Cards getBaseSeqSingle(Card::CardPoint point);
    QVector<Cards> getBomb(Card::CardPoint begin);
    QVector<Cards> getBombJokers();
    QVector<Cards> getBombSingleOrPair(Card::CardPoint begin, PlayHand::HandType type, PlayHand::HandType type2);
    QVector<Cards> getBomb2Single(Card::CardPoint begin, PlayHand::HandType type, PlayHand::HandType type2);


private:
    Player* m_player;
    Cards m_cards;

};

#endif // STRATEGY_H
