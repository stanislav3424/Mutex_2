#include <chrono>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

static constexpr int BarLength = 60;
static constexpr int NumThreads = 12;
static constexpr float FailProbability = 0.1f;
static constexpr char Escape = '\033';
static std::uniform_real_distribution<float> Duration{25.f, 250.f};
static std::mutex ConsoleMutex;

void SetPosition(int Row, int Column) { std::cout << Escape << "[" << Row << ";" << Column << "H"; }

std::string GetThreadIdString()
{
    std::ostringstream Ostringstream;
    Ostringstream << std::this_thread::get_id();
    return Ostringstream.str();
}

void DrawInitialRows()
{
    for (int Index = 0; Index < NumThreads; ++Index)
        std::cout << std::endl;
    std::cout.flush();
}

std::string GetProgressBarPrefix(int ThreadIndex)
{
    std::ostringstream Ostringstream;
    Ostringstream << "Thread" << std::setw(2) << std::setfill(' ') << (ThreadIndex + 1) << ": [";
    return Ostringstream.str();
}

void DrawProgressBarHeader(int ThreadIndex, const std::string& Prefix)
{
    std::lock_guard<std::mutex> Lock(ConsoleMutex);
    SetPosition(ThreadIndex + 1, 1);
    std::cout << Prefix;
    for (int Index = 0; Index < BarLength; ++Index)
        std::cout << ' ';
    std::cout << "] ID:" << GetThreadIdString();
    std::cout.flush();
}

void DrawProgressBarStep(int ThreadIndex, int Position, int PrefixLength, bool bIsError)
{
    const std::string Color = bIsError ? "\033[31m" : "\033[32m";
    std::lock_guard<std::mutex> Lock(ConsoleMutex);
    SetPosition(ThreadIndex + 1, PrefixLength + 1 + Position);
    std::cout << Color << '-' << "\033[0m";
    std::cout.flush();
}

void DrawProgressBarFooter(int ThreadIndex, int PrefixLength, double ElapsedSecs)
{
    std::ostringstream Ostringstream;
    Ostringstream << std::fixed << ElapsedSecs << "s";

    std::lock_guard<std::mutex> Lock(ConsoleMutex);
    SetPosition(ThreadIndex + 1, PrefixLength + BarLength + 3);
    std::cout << Ostringstream.str();
    std::cout.flush();
}

void DrawProgressBar(int ThreadIndex)
{
    const auto Prefix = GetProgressBarPrefix(ThreadIndex);
    const int PrefixLen = static_cast<int>(Prefix.size());

    std::mt19937_64 RandomGen{std::random_device{}()};
    std::uniform_real_distribution<float> Dist{0.f, 1.f};

    DrawProgressBarHeader(ThreadIndex, Prefix);
    auto StartTime = std::chrono::steady_clock::now();
    for (int Position = 0; Position < BarLength; ++Position)
    {
        const std::chrono::milliseconds StepDuration{static_cast<int>(Duration(RandomGen))};
        std::this_thread::sleep_for(StepDuration);
        bool bError = Dist(RandomGen) < FailProbability;
        DrawProgressBarStep(ThreadIndex, Position, PrefixLen, bError);
    }
    auto EndTime = std::chrono::steady_clock::now();

    double Elapsed = std::chrono::duration<double>(EndTime - StartTime).count();
    DrawProgressBarFooter(ThreadIndex, PrefixLen, Elapsed);
}

void RunTest()
{
    DrawInitialRows();

    std::vector<std::jthread> Threads;
    Threads.reserve(NumThreads);
    for (int Index = 0; Index < NumThreads; ++Index)
        Threads.emplace_back(DrawProgressBar, Index);
}

int main()
{
    RunTest();
    SetPosition(NumThreads + 1, 1);
    std::cout << "All threads completed." << std::endl;
    return 0;
}