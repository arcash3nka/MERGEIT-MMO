#include "logging/FileLogger.h"
#include <stdexcept>
#include <utility> // std::move

FileLogger::FileLogger(const std::string& fileName, std::shared_ptr<const ILogFormatter> formatter)
    : fileName_(fileName), formatter_(std::move(formatter)), file_() {
    // сначала проверки, потом ресурс: при отказе файл даже не создаётся
    if (!formatter_) {
        throw std::invalid_argument("FileLogger::FileLogger: formatter is null");
    }
    if (fileName_.empty()) {
        throw std::invalid_argument("FileLogger::FileLogger: empty file name");
    }

    file_.open(fileName_, std::ios::out | std::ios::app);
    if (!file_.is_open()) {
        // исключение из конструктора: деструктор FileLogger не вызовется,
        // но уже созданные поля (file_) удалятся сами — утечки нет
        throw std::runtime_error("FileLogger: не удалось открыть файл «" + fileName_ + "»");
    }
}

void FileLogger::log(const LogEvent& event) {
    file_ << formatter_->format(event) << '\n';
    // flush: запись должна оказаться на диске сразу, а не когда-нибудь —
    // журнал нужен как раз тогда, когда программа упала
    file_.flush();
    if (!file_) {
        throw std::runtime_error("FileLogger: ошибка записи в файл «" + fileName_ + "»");
    }
}

void FileLogger::setFormatter(std::shared_ptr<const ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("FileLogger::setFormatter: formatter is null");
    }
    formatter_ = std::move(formatter);
}

const std::string& FileLogger::fileName() const {
    return fileName_;
}
