#ifndef MUTEXGUARD_H
#define MUTEXGUARD_H

#include "freertos/semphr.h"

class MutexGuard {
{
public:

	explicit MutexGuard(SemaphoreHandle_t mutex) :
			 mutex_(mutex),
			 locked_(mutex && xSemaphoreTake(mutex, portMAX_DELAY) == pdTRUE)
{}



	~MutexGuard()
	{
		 Unlock();
	}

	 void Unlock()
	 {
		 if (locked_)
		 {
			 xSemaphoreGive(mutex_);
			 locked_ = false;
		 }
	 }
   

	bool IsLocked() const
	{
		return locked_;
	}

	// unique ownership, no copy, no assignment
	MutexGuard(const MutexGuard&) = delete;
	MutexGuard& operator=(const MutexGuard&) = delete;


private:
 
	SemaphoreHandle_t mutex_;
	bool locked_;
};

#endif