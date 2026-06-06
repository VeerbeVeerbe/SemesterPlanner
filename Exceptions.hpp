#pragma once
#include <stdexcept>
#include <string>

class StorageError final : public std::runtime_error {
public:
    explicit StorageError(const std::string& msg) : std::runtime_error(msg) {}
};

class EventNotFoundError final : public std::logic_error {
public:
    explicit EventNotFoundError(const std::string& msg) : std::logic_error(msg) {}
};

class EventAlreadyExistsError final : public std::logic_error {
public:
    explicit EventAlreadyExistsError(const std::string& msg) : std::logic_error(msg) {}
};