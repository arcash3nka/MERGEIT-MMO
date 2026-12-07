#include "save/AtomicFileWriter.h"
#include <filesystem>
#include <stdexcept>
#include <system_error> // std::error_code
#include "save/SaveError.h"

AtomicFileWriter::AtomicFileWriter(const std::string& target)
    : target_(target),
      temp_(target + ".tmp"),
      out_(),
      committed_(false) {
    if (target_.empty()) {
        throw SaveError("не указано имя файла");
    }
    // binary: байты пишутся как есть, без замены '\n' на "\r\n" в Windows — иначе CRC не сойдётся
    // trunc: остатки .tmp от прошлой упавшей записи затираются
    out_.open(temp_, std::ios::binary | std::ios::trunc);
    if (!out_) {
        throw SaveError("не удалось открыть для записи «" + temp_ + "»");
    }
}

AtomicFileWriter::~AtomicFileWriter() {
    if (committed_) {
        return;
    }
    // деструктор не бросает исключений: error_code вместо исключения filesystem
    out_.close(); // сначала закрыть: открытый файл в Windows не удалить
    std::error_code ignored;
    std::filesystem::remove(temp_, ignored);
}

void AtomicFileWriter::write(std::string_view bytes) {
    if (committed_) {
        throw std::logic_error("AtomicFileWriter::write: already committed");
    }
    out_.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!out_) {
        throw SaveError("ошибка записи в «" + temp_ + "»");
    }
}

void AtomicFileWriter::commit() {
    if (committed_) {
        throw std::logic_error("AtomicFileWriter::commit: already committed");
    }
    // close сбрасывает буфер на диск; ошибка (нет места) видна только после него
    out_.close();
    if (out_.fail()) {
        throw SaveError("ошибка записи в «" + temp_ + "»");
    }
    std::error_code error;
    std::filesystem::rename(temp_, target_, error); // заменяет старый target целиком
    if (error) {
        throw SaveError("не удалось заменить «" + target_ + "»: " + error.message());
    }
    committed_ = true;
}
