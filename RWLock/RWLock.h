#include <iostream>
#include "semaphore.h"

// Читатели имеют приоритет. Пока кто-то читает, запись заблокирована.
// Если кто-то уже читает, новый читатель заходит сразу, не спрашивая писателя.
// Чтобы писатель начал запись, нужно чтобы вообще никто не читал.
// Писатели могут голодать: непрерывный поток читателей не даёт им зайти.
class RPref {
public:
	void AcquireShared() {
		rmutex.acquire();
		readCount++;
		if (readCount == 1) {
			resource.acquire();
		}
		rmutex.release();
	}

	void ReleaseShared() {
		rmutex.acquire();
		readCount--;
		if (readCount == 0) {
			resource.release();
		}
		rmutex.release();
	}

	void AcquireExclusive() {
		resource.acquire();
	}

	void ReleaseExclusive() {
		resource.release();
	}

private:
	int readCount = 0;
	semaphore resource, rmutex;
};

// Писатели имеют приоритет. Как только появляется хотя бы один писатель,
// новые читатели встают в ожидание - даже если сейчас никто не пишет.
// Уже читающие читатели дочитывают, после чего писатель получает доступ.
// Читатели могут голодать: непрерывный поток писателей не даёт им зайти.
class WPref {
public:
	void AcquireShared() {
		readTry.acquire();
		reader_mutex.acquire();
		readCount_mutex.acquire();
		readCount++;
		if (readCount == 1) {
			writer_mutex.acquire();
		}
		readCount_mutex.release();
		reader_mutex.release();
		readTry.release();
	}

	void ReleaseShared() {
		readCount_mutex.acquire();
		readCount--;
		if (readCount == 0) {
			writer_mutex.release();
		}
		readCount_mutex.release();
	}

	void AcquireExclusive() {
		writeCount_mutex.acquire();
		writeCount++;
		if (writeCount == 1) {
			reader_mutex.acquire();
		}
		writeCount_mutex.release();
	
		writer_mutex.acquire();
	}

	void ReleaseExclusive() {
		writer_mutex.release();

		writeCount_mutex.acquire();
		writeCount--;
		if (writeCount == 0) {
			reader_mutex.release();
		}
		writeCount_mutex.release();
	}

private:
	int readCount=0, writeCount=0;
	semaphore readCount_mutex, writeCount_mutex, readTry, reader_mutex, writer_mutex;
};

// Справедливая очередь: заявки обслуживаются в порядке поступления.
// Читатели могут читать одновременно, но новый читатель не проскочит
// перед уже ожидающим писателем, благодаря serviceQueue.
// Ни читатели, ни писатели не голодают.
class FairLock {
public:

	// Exclusive (writers)
	void AcquireExclusive() {
		serviceQueue.acquire();
		resource.acquire();
		serviceQueue.release();
	}

	void ReleaseExclusive() {
		resource.release();
	}

	// Shared (readers)
	void AcquireShared() {
		serviceQueue.acquire();
		rmutex.acquire();
		readCount++;
		if (readCount == 1) {
			resource.acquire();
		}
		serviceQueue.release();
		rmutex.release();
	}

	void ReleaseShared() {
		rmutex.acquire();
		readCount--;
		if (readCount == 0) {
			resource.release();
		}
		rmutex.release();
	}

private:
	int readCount = 0;
	semaphore resource, rmutex, serviceQueue;
};

enum class Mode { ReaderPriority, WriterPriority, Fair };

// Класс обертка для выбора конкретного режима работы RWLock
class RWLock {
public:
	explicit RWLock(Mode mode = Mode::Fair) : mode(mode) {}
	
	void AcquireShared() {
		switch (mode) {
		case Mode::ReaderPriority: rpref.AcquireShared(); break;
		case Mode::WriterPriority: wpref.AcquireShared(); break;
		case Mode::Fair: fair.AcquireShared(); break;
		}
	}

	void ReleaseShared() {
		switch (mode) {
		case Mode::ReaderPriority: rpref.ReleaseShared(); break;
		case Mode::WriterPriority: wpref.ReleaseShared(); break;
		case Mode::Fair: fair.ReleaseShared(); break;
		}
	}

	void AcquireExclusive() {
		switch (mode) {
		case Mode::ReaderPriority: rpref.AcquireExclusive(); break;
		case Mode::WriterPriority: wpref.AcquireExclusive(); break;
		case Mode::Fair: fair.AcquireExclusive(); break;
		}
	}

	void ReleaseExclusive() {
		switch (mode) {
		case Mode::ReaderPriority: rpref.ReleaseExclusive(); break;
		case Mode::WriterPriority: wpref.ReleaseExclusive(); break;
		case Mode::Fair: fair.ReleaseExclusive(); break;
		}
	}

private:
	const Mode mode;
	RPref rpref;
	WPref wpref;
	FairLock  fair;
};