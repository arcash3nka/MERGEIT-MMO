#pragma once
#include <string>

// строка -> строковый литерал JSON в кавычках (RFC 8259)
// " и \ экранируются обратным слешем, управляющие символы (< 0x20) — \n, \t ... или \u00XX
// байты UTF-8 (кириллица) остаются как есть: JSON — это текст в UTF-8
// одна функция на весь проект: журнал (JsonFormatter, ЛР4) и сохранения (JsonWriter, ЛР5)
std::string jsonString(const std::string& text);
