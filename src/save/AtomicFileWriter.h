#pragma once
#include <fstream>
#include <string>
#include <string_view>

// RAII-запись файла
// target: временный файл рядом с целевым
// write: дописывает байты
// commit: закрывает файл и одним rename ставит на место target
class AtomicFileWriter {
private:
    std::string target_;
    std::string temp_;
    std::ofstream out_;
    bool committed_;

public:
    explicit AtomicFileWriter(const std::string& target); // не открылся -> SaveError
    ~AtomicFileWriter();

    // владеет открытым файлом: копия закрыла бы и удалила его дважды
    AtomicFileWriter(const AtomicFileWriter&) = delete;
    AtomicFileWriter& operator=(const AtomicFileWriter&) = delete;
    AtomicFileWriter(AtomicFileWriter&&) = delete;
    AtomicFileWriter& operator=(AtomicFileWriter&&) = delete;

    void write(std::string_view bytes); // ошибка записи -> SaveError
    void commit();                      // закрыть и заменить target; ошибка -> SaveError, target не тронут
};
