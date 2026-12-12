ИТ-11/12 Фадеев Артём
# RWLock
### Задание

Напишите код RWLock со справедливым распределением (без голодания потоков).<br>
Используйте описание из:
[https://en.wikipedia.org/wiki/Readers%E2%80%93writers_problem](https://en.wikipedia.org/wiki/Readers%E2%80%93writers_problem)

Интерфейс:

```cpp
class RWLock {

    // Exclusive (writers)
    void AcquireExclusive();
    void ReleaseExclusive();

    // Shared (readers)
    void AcquireShared();
    void ReleaseShared();

};
```

Продвинутое задание:

Доработайте класс настройкой режима работы:

- приоритет читателей
- приоритет писателей
- справедливое распределение
