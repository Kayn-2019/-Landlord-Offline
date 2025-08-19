#include "strategy.h"
#include <QMap>


Strategy::Strategy(Player *player, const Cards &cards) : m_player(player), m_cards(cards)
{

}

Cards Strategy::makeStrategy()
{
    // 得到上次出牌玩家和出牌
    Player* pendPlayer = m_player->getPendPlayer();
    Cards pendCards = m_player->getPendCards();

    // 判读上次出牌的玩家是不是自己
    if (pendPlayer == m_player || pendPlayer == nullptr)
    {
        return firstPlay();
    }
    else
    {
        PlayHand type(pendCards);
        Cards beatCards = getGreaterCards(type);
        bool shouldBeat = whetherToBeat(beatCards);
        if (shouldBeat)
        {
            return beatCards;
        }
        else
        {
            return Cards();
        }
    }
    return Cards();
}

Cards Strategy::firstPlay()
{

}

Cards Strategy::getGreaterCards(PlayHand type)
{
    Player* pendPlayer = m_player->getPendPlayer();
    if (pendPlayer != nullptr && pendPlayer->getRole() != m_player->getRole() && pendPlayer->getCards().cardCount() <= 3)
    {
        QVector<Cards> bombs = findCardsByCount(4);
        for (int i=0; i<bombs.size(); ++i)
        {
            if(PlayHand(bombs[i]).canBeat(type))
            {
                return bombs[i];
            }
        }
        Cards sj = findSamePointCards(Card::Card_SJ, 1);
        Cards bj = findSamePointCards(Card::Card_BJ, 1);
        if (!sj.isEmpty() && !bj.isEmpty())
        {
            Cards jokers;
            jokers << sj << bj;
            return jokers;
        }
    }

    Player* nextPlayer = m_player->getNextPlayer();
    Cards remain = m_cards;
    remain.remove(Strategy(m_player, remain).pickOptimalSeqSingles());


    auto beatCard = std::bind([=](const Cards& cards){
        QVector<Cards> beatCardsArray = Strategy(m_player, cards).findCardType(type, true);
        if (!beatCardsArray.isEmpty())
        {
            if (m_player->getRole()!=nextPlayer->getRole() && nextPlayer->getCards().cardCount()<=2)
            {
                return beatCardsArray.back();
            }
            else
            {
                return beatCardsArray.front();
            }
        }
    }, std::placeholders::_1);
    Cards cs;
    if (!(cs=beatCard(remain)).isEmpty())
    {
        return cs;
    }
    else
    {
        if(!(cs=beatCard(m_cards)).isEmpty()) return cs;
    }
    return Cards();
}

Cards Strategy::findSamePointCards(Card::CardPoint point, int count)
{
    if (point < Card::Card_3 || point > Card::Card_BJ || count < 1 || count > 4)
    {
        return Cards();
    }
    if (point == Card::Card_SJ || point == Card::Card_BJ)
    {
        if (count > 1)
        {
            return Cards();
        }

        Card card;
        card.setPoint(point);
        card.setSuit(Card::Suit_Begin);
        if (m_cards.contains(card))
        {
            Cards cards;
            cards.add(card);
            return cards;
        }
        return Cards();
    }
    int findCount = 0;
    Cards findCards;
    for (int suit = Card::Suit_Begin+1; suit < Card::Suit_End; suit++)
    {
        Card card;
        card.setPoint(point);
        card.setSuit((Card::CardSuit)suit);
        if (m_cards.contains(card))
        {
            findCount ++;
            findCards.add(card);
            if (findCount == count)
            {
                return findCards;
            }
        }
    }
    return Cards();
}

QVector<Cards> Strategy::findCardsByCount(int count)
{
    if (count < 1 || count > 4)
    {
        return QVector<Cards>();
    }

    QVector<Cards> cardsArray;
    for (Card::CardPoint point = Card::Card_3; point < Card::Card_End; point = (Card::CardPoint)(point+1))
    {
        if (m_cards.pointCount(point) == count)
        {
            Cards cs = findSamePointCards(point, count);
            cardsArray.push_back(cs);
        }
    }
    return cardsArray;
}

Cards Strategy::getRangeCards(Card::CardPoint begin, Card::CardPoint end)
{
    Cards rangeCards;
    for (Card::CardPoint point = begin; point < end; point = (Card::CardPoint)(point + 1))
    {
        int count = m_cards.pointCount(point);
        Cards cs = findSamePointCards(point, count);
        rangeCards << cs;
    }
    return rangeCards;
}

QVector<Cards> Strategy::findCardType(PlayHand hand, bool beat)
{
    PlayHand::HandType type = hand.getHandType();
    Card::CardPoint point = hand.getCardPoint();
    int extra = hand.getExtra();

    // 确定起始点数；
    Card::CardPoint beginPoint = beat ? Card::CardPoint(point + 1) : Card::Card_3;

    switch(type)
    {
    case PlayHand::Hand_Single:
        return getCards(beginPoint, 1);
    case PlayHand::Hand_Pair:
        return getCards(beginPoint, 2);
    case PlayHand::Hand_Triple:
        return getCards(beginPoint, 3);
    case PlayHand::Hand_Triple_Single:
        return getTripleSingleOrPair(beginPoint, PlayHand::Hand_Single);
    case PlayHand::Hand_Triple_Pair:
        return getTripleSingleOrPair(beginPoint,PlayHand::Hand_Pair);
    case PlayHand::Hand_Plane:
        return getPlane(beginPoint);
    case PlayHand::Hand_Plane_Two_Single:
        return getPlane2SingleOr2Pair(beginPoint, PlayHand::Hand_Single);
    case PlayHand::Hand_Plane_Two_Pair:
        return getPlane2SingleOr2Pair(beginPoint, PlayHand::Hand_Pair);
    case PlayHand::Hand_Seq_Single:
    {
        CardInfo info;
        info.begin = beginPoint;
        info.end = Card::Card_10;
        info.extra = extra;
        info.number = 1;
        info.base = 5;
        info.beat = beat;
        info.getSeq = &Strategy::getBaseSeqSingle;
        return getSeqPairOrSeqSingle(info);
    }
    case PlayHand::Hand_Seq_Pair:
    case PlayHand::Hand_Bomb:
        return getBomb(beginPoint);
    case PlayHand::Hand_Bomb_Single:
        return getBombSingleOrPair(beginPoint, PlayHand::Hand_Bomb_Single, PlayHand::Hand_Single);
    case PlayHand::Hand_Bomb_Pair:
        return getBombSingleOrPair(beginPoint, PlayHand::Hand_Bomb_Pair, PlayHand::Hand_Pair);
    case PlayHand::Hand_Bomb_Two_Single:
        return getBombSingleOrPair(beginPoint, PlayHand::Hand_Bomb_Two_Single, PlayHand::Hand_Single);
    case PlayHand::Hand_Bomb_Jokers:
        return getBombJokers();
    case PlayHand::Hand_Bomb_Jokers_Single:
        return getBombSingleOrPair(beginPoint, PlayHand::Hand_Bomb_Jokers_Single, PlayHand::Hand_Single);
    case PlayHand::Hand_Bomb_Jokers_Pair:
        return getBombSingleOrPair(beginPoint, PlayHand::Hand_Bomb_Jokers_Pair, PlayHand::Hand_Pair);
    case PlayHand::Hand_Bomb_Jokers_Two_Single:
        return getBombSingleOrPair(beginPoint, PlayHand::Hand_Bomb_Jokers_Two_Single, PlayHand::Hand_Single);
    default:
        return QVector<Cards>();
    }
}

void Strategy::pickSeqSingles(QVector<QVector<Cards> > &allSeqRecord, QVector<Cards> &seqSingle, Cards &cards)
{
    QVector<Cards> allSeq = Strategy(m_player, cards).findCardType(PlayHand(PlayHand::Hand_Seq_Single, Card::Card_Begin, 0), false);
    if (allSeq.isEmpty())
    {
        allSeqRecord << seqSingle;
    }
    else
    {
        for (int i=0; i<allSeq.size(); ++i)
        {
            Cards tmp = allSeq.at(i);
            cards.remove(tmp);
            seqSingle.push_back(tmp);
            pickSeqSingles(allSeqRecord, seqSingle, cards);
            seqSingle.pop_back();
            cards.add(tmp);
        }
    }
}

QVector<Cards> Strategy::pickOptimalSeqSingles()
{
    QVector<QVector<Cards>> seqRecord;
    QVector<Cards> seqSingles;
    Cards save = m_cards;
    save.remove(findCardsByCount(4));
    save.remove(findCardsByCount(3));
    pickSeqSingles(seqRecord, seqSingles, save);
    if(seqRecord.isEmpty())
    {
        return QVector<Cards>();
    }

    // 遍历容器
    QMap<int, int> seqMarks;
    for(int i=0; i<seqRecord.size(); ++i)
    {
        Cards backupCards = m_cards;
        QVector<Cards> seqArray = seqRecord[i];
        backupCards.remove(seqArray);

        // 判断剩下的单牌是数量, 数量越少,顺子的组合就越合理
        QVector<Cards> singleArray = Strategy(m_player, backupCards).findCardsByCount(1);

        CardList cardList;
        for(int j=0; j<singleArray.size(); ++j)
        {
            cardList << singleArray[j].toCardList();
        }
        // 找点数相对较大一点顺子
        int mark = 0;
        for(int j=0; j<cardList.size(); ++j)
        {
            mark += cardList[j].point() + 15;
        }
        seqMarks.insert(i, mark);
    }

    // 遍历map
    int value = 0;
    int comMark = 1000;
    auto it = seqMarks.constBegin();
    for(;it!=seqMarks.constEnd(); ++it)
    {
        if(it.value() < comMark)
        {
            comMark = it.value();
            value = it.key();
        }
    }

    return seqRecord[value];
}

QVector<Cards> Strategy::getCards(Card::CardPoint begin, int number)
{
    QVector<Cards> findCardsArray;
    for (Card::CardPoint pt=begin; pt < Card::Card_End; pt = (Card::CardPoint)(pt+1))
    {
        // 不拆其他牌型
        if (m_cards.pointCount(pt) == number)
        {
            Cards cs = findSamePointCards(pt, number);
            findCardsArray << cs;
        }
    }
    return findCardsArray;
}




QVector<Cards> Strategy::getTripleSingleOrPair(Card::CardPoint begin, PlayHand::HandType type)
{
    QVector<Cards> findCardsArray = getCards(begin, 3);
    if(!findCardsArray.isEmpty())
    {
        // 将找到的牌从用户手中删除
        Cards remainCards = m_cards;
        remainCards.remove(findCardsArray);
        Strategy st(m_player, m_cards);
        QVector<Cards> cardsArray = st.findCardType(PlayHand(type, Card::Card_Begin, 0), false);
        if(!cardsArray.isEmpty())
        {
            for (int i=0; i<findCardsArray.size(); ++i)
            {
                findCardsArray[i].add(cardsArray.at(0));
            }
        }
        else
        {
            findCardsArray.clear();
        }
    }
    return findCardsArray;
}

QVector<Cards> Strategy::getPlane(Card::CardPoint begin)
{
    QVector<Cards> findCardsArray;
    for(Card::CardPoint point = begin; point <= Card::Card_K; point = (Card::CardPoint)(point+1))
    {
        Cards prevCards = findSamePointCards(point, 3);
        Cards nextCards = findSamePointCards((Card::CardPoint)(point+1), 3);
        if(!prevCards.isEmpty() && !nextCards.isEmpty())
        {
            Cards tmp;
            tmp << prevCards << nextCards;
            findCardsArray << tmp;
        }
    }
    return findCardsArray;
}

QVector<Cards> Strategy::getPlane2SingleOr2Pair(Card::CardPoint begin, PlayHand::HandType type)
{
    // 找飞机
    QVector<Cards> findCardsArray = getPlane(begin);
    if(!findCardsArray.isEmpty())
    {
        // 将找到的牌从用户手中删除
        Cards remainCards = m_cards;
        remainCards.remove(findCardsArray);
        // 搜索牌型
        // 搜索单牌或者成对的牌
        Strategy st(m_player, remainCards);
        QVector<Cards> cardsArray = st.findCardType(PlayHand(type, Card::Card_Begin, 0), false);
        if(cardsArray.size() >= 2)
        {
            // 找到了, 将其添加到飞机组合中
            for(int i=0; i<findCardsArray.size(); ++i)
            {
                Cards tmp;
                tmp << cardsArray[0] << cardsArray[1];
                findCardsArray[i].add(tmp);
            }
        }
        else
        {
            findCardsArray.clear();
        }
    }
    return findCardsArray;
}

QVector<Cards> Strategy::getSeqPairOrSeqSingle(Strategy::CardInfo &info)
{
    QVector<Cards> findCardsArray;
    if (info.beat)
    {
        for (Card::CardPoint begin = info.begin; begin <= info.end; (Card::CardPoint)(begin+1))
        {
            bool found = true;
            Cards seqCards;
            for(int i=0; i<info.extra; ++i)
            {
                Cards cards = findSamePointCards((Card::CardPoint)(begin+i), info.number);
                if (cards.isEmpty() || (begin + info.extra >= Card::Card_2))
                {
                    found = false;
                    seqCards.clear();
                    break;
                }
                else
                {
                    seqCards << cards;
                }
            }
            if (found)
            {
                findCardsArray << seqCards;
                return findCardsArray;
            }
        }
    }
    else
    {
        for (Card::CardPoint begin = info.begin; begin <= info.end; begin = (Card::CardPoint)(begin+1))
        {
            Cards baseSeq = (this->*info.getSeq)(begin);
            if (baseSeq.isEmpty())
            {
                continue;
            }
            findCardsArray << baseSeq;
            int followed = info.base;
            Cards alreadyFollowedCards;
            while (true)
            {
                Card::CardPoint followedPoint = Card::CardPoint(begin + followed);
                if (followedPoint >= Card::Card_2)
                {
                    break;
                }
                Cards followedCards = findSamePointCards(followedPoint, info.number);
                if (followedCards.isEmpty())
                {
                    break;
                }
                else
                {
                    alreadyFollowedCards << followedCards;
                    Cards newSeq = baseSeq;
                    newSeq << alreadyFollowedCards;;
                    findCardsArray << newSeq;
                    followed++;
                }
            }
        }
    }
    return findCardsArray;
}

Cards Strategy::getBaseSeqPair(Card::CardPoint point)
{
    Cards cs0 = findSamePointCards(point, 2);
    Cards cs1 = findSamePointCards((Card::CardPoint)(point+1), 2);
    Cards cs2 = findSamePointCards((Card::CardPoint)(point+2), 2);
    Cards baseSeq;
    if (!cs0.isEmpty() && !cs1.isEmpty() && !cs2.isEmpty())
    {
        baseSeq << cs0 << cs1 << cs2;
    }
    return baseSeq;
}

Cards Strategy::getBaseSeqSingle(Card::CardPoint point)
{
    Cards cs0 = findSamePointCards(point, 1);
    Cards cs1 = findSamePointCards((Card::CardPoint)(point+1), 1);
    Cards cs2 = findSamePointCards((Card::CardPoint)(point+2), 1);
    Cards cs3 = findSamePointCards((Card::CardPoint)(point+3), 1);
    Cards cs4 = findSamePointCards((Card::CardPoint)(point+4), 1);
    Cards baseSeq;
    if (!cs0.isEmpty() && !cs1.isEmpty() && cs2.isEmpty() && cs3.isEmpty() && cs4.isEmpty())
    {
        baseSeq << cs0 << cs1 << cs2 << cs3 << cs4;
    }
    return baseSeq;
}



QVector<Cards> Strategy::getBomb(Card::CardPoint begin)
{
    QVector<Cards> findCardsArray;
    for(Card::CardPoint point = begin; point < Card::Card_End; point = (Card::CardPoint)(point+ 1))
    {
        Cards cs = findSamePointCards(point, 4);
        if (!cs.isEmpty())
        {
            findCardsArray << cs;
        }
    }
    return findCardsArray;
}

QVector<Cards> Strategy::getBombJokers()
{
    QVector<Cards> findCardsArray;
    Cards cs1 = findSamePointCards(Card::Card_SJ, 1);
    Cards cs2 = findSamePointCards(Card::Card_BJ, 1);
    if (!cs1.isEmpty() && !cs2.isEmpty())
    {
        Cards tmp;
        tmp.add(cs1);
        tmp.add(cs2);
        findCardsArray << tmp;
    }
    return findCardsArray;
}

QVector<Cards> Strategy::getBombSingleOrPair(Card::CardPoint begin, PlayHand::HandType type, PlayHand::HandType type2)
{
    QVector<Cards> findCardsArray;
   if (type==PlayHand::Hand_Bomb_Single || type == PlayHand::Hand_Bomb_Pair)
   {
       findCardsArray = getBomb(begin);
   }
   else if (type==PlayHand::Hand_Bomb_Jokers_Single || type == PlayHand::Hand_Bomb_Jokers_Pair)
   {
       findCardsArray = getBombJokers();
   }

   if (!findCardsArray.isEmpty())
   {
       Cards remainCards = m_cards;
       remainCards.remove(findCardsArray);
       Strategy st(m_player, remainCards);
       QVector<Cards> cardsArray = st.findCardType(PlayHand(type2, Card::Card_Begin, 0), false);
       if(cardsArray.size() >= 2)
       {
           for (int i=0; i<findCardsArray.size(); ++i)
           {
               findCardsArray[i].add(cardsArray.at(0));
           }
       }
       else
       {
           findCardsArray.clear();
       }
   }
   return findCardsArray;
}

QVector<Cards> Strategy::getBomb2Single(Card::CardPoint begin, PlayHand::HandType type, PlayHand::HandType type2)
{
    QVector<Cards> findCardsArray;
    if (type==PlayHand::Hand_Bomb_Two_Single)
    {
        findCardsArray = getBomb(begin);
    }
    else if (type==PlayHand::Hand_Bomb_Jokers_Two_Single)
    {
        findCardsArray = getBombJokers();
    }
    if (!findCardsArray.isEmpty())
    {
        Cards remainCards = m_cards;
        remainCards.remove(findCardsArray);
        Strategy st(m_player, remainCards);
        QVector<Cards> cardsArray = st.findCardType(PlayHand(type2, Card::Card_Begin, 0), false);
        if(!cardsArray.isEmpty())
        {
            for (int i=0; i<findCardsArray.size(); ++i)
            {
                Cards tmp;
                tmp << cardsArray[0] << cardsArray[1];
                findCardsArray[i].add(tmp);
            }
        }
        else
        {
            findCardsArray.clear();
        }
    }
    return findCardsArray;
}
