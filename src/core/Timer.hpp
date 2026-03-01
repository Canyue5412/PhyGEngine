//帧计数、deltaTime
#pragma once
#include <chrono>

namespace phy
{
	class Timer
	{
		using Clock = std::chrono::high_resolution_clock;
		using TimePoint = Clock::time_point;

	public:
		Timer() : lastTime(Clock::now()){}

		// 获取deltaTime(s)
		float Tick()
		{
			auto now = Clock::now();
			float dt = std::chrono::duration<float>(now - lastTime).count();
			lastTime = now;
			return dt;
		}

		//获取当前时间(s)
		float Elapsed()
		{
			auto now = Clock::now();
			return std::chrono::duration<float>(now - startTime).count();
		}

	private:
		TimePoint startTime = Clock::now();
		TimePoint lastTime;
	};
}