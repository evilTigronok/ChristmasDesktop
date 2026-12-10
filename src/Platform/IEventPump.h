
#pragma once

class IEventPump
{
public:
    virtual ~IEventPump() = default;

    // Возвращает false, когда приложение
    // должно завершить работу.
    virtual bool ProcessEvents() = 0;
};
