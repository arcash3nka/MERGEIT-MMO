#include "save/GameSaver.h"
#include <stdexcept>
#include "game/GameFacade.h"
#include "save/AtomicFileWriter.h"
#include "save/Crc32.h"
#include "save/MementoSerializer.h"
#include "save/SaveError.h"
#include "save/SaveFormat.h"

void GameSaver::save(const GameMemento& memento, const std::string& fileName) {
    const std::string body = MementoSerializer::toText(memento);

    if (crc32(body) != memento.checksum()) {
        throw std::logic_error("GameSaver::save: memento checksum does not match its text");
    }

    if (body.size() > SaveFormat::kMaxBodySize) {
        throw SaveError("снимок больше допустимого размера файла");
    }

    AtomicFileWriter file(fileName);
    file.write(SaveFormat::kSignature);
    file.write("\n");
    file.write(std::string(SaveFormat::kVersionKey) + " " + std::to_string(memento.version()) + "\n");
    file.write(std::string(SaveFormat::kChecksumKey) + " " + SaveFormat::checksumToHex(memento.checksum()) + "\n");
    file.write(body);
    file.commit();
}

void GameSaver::save(const GameFacade& game, const std::string& fileName) {
    save(game.createMemento(), fileName);
}
