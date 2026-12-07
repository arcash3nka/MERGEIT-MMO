#pragma once

class GameMediator;

// ключ доступа к восстановлению из сохранения (идиома PassKey)
// методы restore у Unit, NeutralObject и Base публичные, но требуют этот ключ первым параметром,
// а создать ключ может только GameMediator — он один собирает мир из снимка
// так «дружба» выдаётся ровно на эти методы, а не на всё приватное содержимое классов

class RestoreKey {
private:
    friend class GameMediator;

    RestoreKey() {}
};
