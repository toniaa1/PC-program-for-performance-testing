#include "benchmark.hpp"

struct CycleTimer {
    unsigned long long startc;
    void start() {
        unsigned int dummy;
        _mm_lfence();
        startc = __rdtsc();
    }
    unsigned long long stop() {
        _mm_lfence();
        unsigned long long end= __rdtsc();
        return end - startc;
    }
};

double measure_freq() {
    CycleTimer timer;
    LARGE_INTEGER qpc_start, qpc_end, qpc_freq;
    QueryPerformanceFrequency(&qpc_freq);
    QueryPerformanceCounter(&qpc_start);
    timer.start();
    Sleep(1000);
    auto cycles = timer.stop();
    QueryPerformanceCounter(&qpc_end);
    double seconds = (double)(qpc_end.QuadPart - qpc_start.QuadPart) / qpc_freq.QuadPart;
    return (cycles) / seconds;
}

#include <sstream>
#include <string>

std::string printinfo() {
    std::stringstream ss;

    int cpuinfo[4] = { 0 };
    __cpuid(cpuinfo, 0);
    char vendor[13];
    *(int*)&vendor[0] = cpuinfo[1];
    *(int*)&vendor[4] = cpuinfo[3];
    *(int*)&vendor[8] = cpuinfo[2];
    vendor[12] = '\0';
    ss << "CPU Vendor: " << vendor << "\n";

    __cpuid(cpuinfo, 0x80000000);
    unsigned int ids = cpuinfo[0];
    if (ids >= 0x80000004) {
        char cpubrand[64] = { 0 };
        __cpuid((int*)(cpuinfo), 0x80000002);
        memcpy(cpubrand, cpuinfo, 16);
        __cpuid((int*)(cpuinfo), 0x80000003);
        memcpy(cpubrand + 16, cpuinfo, 16);
        __cpuid((int*)(cpuinfo), 0x80000004);
        memcpy(cpubrand + 32, cpuinfo, 16);
        ss << "CPU Brand: " << cpubrand << "\n";
    }

    double freq = measure_freq();
    ss << "Frequency: " << (freq / 1e6) << " MHz\n";

    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    ss << "Logical Processors: " << sysInfo.dwNumberOfProcessors << "\n";

    ss << "Architecture: ";
    switch (sysInfo.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_AMD64: ss << "x64\n"; break;
    case PROCESSOR_ARCHITECTURE_ARM:   ss << "ARM\n"; break;
    case PROCESSOR_ARCHITECTURE_INTEL: ss << "x86\n"; break;
    default:                           ss << "Unknown\n"; break;
    }

    DWORD length = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, NULL, &length);
    if (length > 0) {
        PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX buffer = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)malloc(length);
        if (buffer && GetLogicalProcessorInformationEx(RelationProcessorCore, buffer, &length)) {
            int physicalCores = 0;
            BYTE* ptr = (BYTE*)buffer;
            while (ptr < (BYTE*)buffer + length) {
                PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX info = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)ptr;
                if (info->Relationship == RelationProcessorCore) physicalCores++;
                ptr += info->Size;
            }
            ss << "Physical Cores: " << physicalCores << "\n";
        }
        free(buffer);
    }

    return ss.str();
}


std::vector<double> arithm_op() {

    std::vector<double> results;
    double freq = measure_freq();
    volatile int ITER=100'000'000;
    //add
    const auto startadd = std::chrono::high_resolution_clock::now();
    __asm {
            mov ecx, ITER
        loop_add:
            add eax, ebx
            dec ecx
            jnz loop_add
    }
    const auto endadd = std::chrono::high_resolution_clock::now();
    auto timeadd = endadd - startadd;
    //mul
    const auto startmul = std::chrono::high_resolution_clock::now();
    __asm  {
        mov ecx, ITER
        loop_mul:
            mul ebx
            dec ecx
            jnz loop_mul
    }
    const auto endmul = std::chrono::high_resolution_clock::now();
    auto timemul = endmul - startmul;
    //fadd
    const auto startfadd = std::chrono::high_resolution_clock::now();
    __asm {
        mov ecx, ITER
        loop_fadd :
        fadd st(0), st(1)
            dec ecx
            jnz loop_fadd
    }
    const auto endfadd = std::chrono::high_resolution_clock::now();
    auto timefadd = endfadd - startfadd;
    //fmul
    const auto startfmul = std::chrono::high_resolution_clock::now();
    __asm {
        mov ecx, ITER
        loop_fmul:
        fmul
            dec ecx
            jnz loop_fmul
    }
    const auto endfmul = std::chrono::high_resolution_clock::now();
    auto timefmul = endfmul - startfmul;

    
    auto avg_time_int = (timeadd + timemul) / 2; 
    auto avg_time_fp = (timefadd + timefmul) / 2;

    long long avg_time_int_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(avg_time_int).count();
    long long avg_time_fp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(avg_time_fp).count();

    long long avg_time_int_s = avg_time_int_ns / 1e9;
    long long avg_time_fp_s = avg_time_int_ns / 1e9;

    double time_per_int_op_ns = static_cast<double>(avg_time_int_ns) / ITER;
    double time_per_fp_op_ns = static_cast<double>(avg_time_fp_ns) / ITER;

    double cycles_per_int_op = time_per_int_op_ns * (freq / 1e9); 
    double cycles_per_fp_op = time_per_fp_op_ns * (freq / 1e9);

    results.push_back(time_per_int_op_ns);
    results.push_back(cycles_per_int_op);
    results.push_back(time_per_fp_op_ns);
    results.push_back(cycles_per_fp_op);
    
    double iops = ((double)ITER / avg_time_int_ns)*1e9;
    double flops = ((double)ITER / avg_time_fp_ns)*1e9;
    results.push_back(iops);
    results.push_back(flops);

    printf("Time per integer operation: %.3f ns, %.2f cycles\n", time_per_int_op_ns, cycles_per_int_op);
    printf("Time per floating-point operation: %.3f ns, %.2f cycles\n", time_per_fp_op_ns, cycles_per_fp_op);
    printf("Iops: %.3f \n", iops);
    printf("Flops: %.3f\n", flops);

    return results;

    
}

unsigned char* getRandomPlain(unsigned int length){
    
    unsigned char* plain = new unsigned char[length];
    for (unsigned int i = 0; i < length; i++) {
        plain[i] = rand() % 256;
    }

    return plain;

}

std::vector<double> testArithmeticOperationsInt() {
    volatile int array_size=100'000;

    std::vector<double> results;
    
    for(int array_size=100'000;array_size<=1'000'000;array_size+=100'000)
    {
        size_t n = static_cast<size_t>(array_size);
        std::vector<int> array(n);

        int x = 0;
        int y = 1;
        int z = 0;

        const auto startfib = std::chrono::high_resolution_clock::now();
        for (size_t i = 0; i < n; ++i) {
            z = x + y;
            x = y;
            y = z;
        }
        const auto endfib = std::chrono::high_resolution_clock::now();
        auto timefib = endfib - startfib;
        long long avg_time_fib = std::chrono::duration_cast<std::chrono::nanoseconds>(timefib).count();

        if (!array.empty()) array[0] = x + y + z;
        results.push_back(avg_time_fib / 10e9);
    }

    return results;
}

std::vector<double> testArithmeticOperationsFP() {

    std::vector<double> results;
    volatile int array_size;


    for(array_size=100;array_size<=1000;array_size+=100)
    {
        size_t n = static_cast<size_t>(array_size);

        const size_t max_allowed = (size_t)1 << 30;
        if (n > 0 && n > (max_allowed / n)) {
            exit(1);
        }

        size_t size = n * n;

        std::vector<float> A(size), B(size), C(size);

        std::mt19937 gen(std::random_device{}());
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);

        for (size_t i = 0; i < size; ++i) {
            A[i] = dist(gen);
            B[i] = dist(gen);
        }

        std::fill(C.begin(), C.end(), 0.0f);

        const auto startmat = std::chrono::high_resolution_clock::now();

        for (size_t i = 0; i < n; ++i) {
            size_t row = i * n;
            for (size_t j = 0; j < n; ++j) {
                float sum = 0.0f;
                for (size_t k = 0; k < n; ++k) {
                    sum += A[row + k] * B[k * n + j];
                }
                C[row + j] = sum;
            }
        }

        const auto endmat = std::chrono::high_resolution_clock::now();
        auto timemat = endmat - startmat;
        long long avg_time_mat = std::chrono::duration_cast<std::chrono::nanoseconds>(timemat).count();

        results.push_back(avg_time_mat / 10e9);

        volatile float sink = 0.0f;
        for (size_t i = 0; i < std::min<size_t>(10, size); ++i) sink += C[i];

        (void)sink;
    }

    return results;
}

std::vector<double> testAES() {

    const unsigned int MEGABYTE = 1024 * 1024 * sizeof(unsigned char);
    std::vector<double> results;
    unsigned int megabytesCount;
    unsigned char key[] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
    srand(std::time(nullptr));
    for(megabytesCount=10;megabytesCount<=100; megabytesCount+=10)
    {
        unsigned int plainLength = megabytesCount * MEGABYTE;
        unsigned char* plain = getRandomPlain(plainLength);
        AES aes(AESKeyLength::AES_128);
        auto start = std::chrono::high_resolution_clock::now();
        unsigned char* out = aes.EncryptECB(plain, plainLength, key);
        auto end = std::chrono::high_resolution_clock::now();
        auto delta = end - start;
        long long time = std::chrono::duration_cast<std::chrono::nanoseconds>(delta).count();
        delete[] plain;
        delete[] out;
        results.push_back(time / 10e9);
    }

    
    return results;
}

bool compress(const char* inputPath, const char* outputPath){

    LZ4F_preferences_t prefs{};
    prefs.compressionLevel = 0;
    prefs.frameInfo.blockSizeID = LZ4F_max4MB;


    std::ifstream in(inputPath, std::ios::binary);
    if (!in) {
        std::cerr << "Cannot open input file\n";
        return false;
    }

    std::ofstream out(outputPath, std::ios::binary);
    if (!out) {
        std::cerr << "Cannot open output file\n";
        return false;
    }

    const size_t BUFFER_SIZE = 1024 * 64;
    std::vector<char> inBuf(BUFFER_SIZE);
    std::vector<char> outBuf(LZ4F_compressBound(BUFFER_SIZE, &prefs));

    LZ4F_compressionContext_t ctx;
    LZ4F_errorCode_t err = LZ4F_createCompressionContext(&ctx, LZ4F_VERSION);
    if (LZ4F_isError(err)) {
        std::cerr << "Error creating context\n";
        return false;
    }

  
    size_t headerSize = LZ4F_compressBegin(ctx, outBuf.data(), outBuf.size(), &prefs);
    if (LZ4F_isError(headerSize)) {
        std::cerr << "Error starting frame\n";
        return false;
    }
    out.write(outBuf.data(), headerSize);

    while (true)
    {
        in.read(inBuf.data(), inBuf.size());
        size_t readBytes = in.gcount();
        if (readBytes == 0) break;

        size_t compSize = LZ4F_compressUpdate(
            ctx,
            outBuf.data(), outBuf.size(),
            inBuf.data(), readBytes,
            nullptr
        );

        if (LZ4F_isError(compSize)) {
            std::cerr << "Error during compression\n";
            return false;
        }

        out.write(outBuf.data(), compSize);
    }

 
    size_t endSize = LZ4F_compressEnd(ctx, outBuf.data(), outBuf.size(), nullptr);
    if (LZ4F_isError(endSize)) {
        std::cerr << "Error ending frame\n";
        return false;
    }
    out.write(outBuf.data(), endSize);

    LZ4F_freeCompressionContext(ctx);
    return true;
}

std::vector<double> testCompression() {
    std::vector<double> results;
    auto start = std::chrono::high_resolution_clock::now();
    char sample[38];
    char dest[42];
    double time;
    double timef=0;
    for(int i=0;i<5;i++)
    {
        snprintf(sample, 37, "../scs_project/samples/sample_%d.tar", i+1);
        snprintf(dest, 41, "../scs_project/samples/sample_%d.tar.lz4", i+1);
        compress(sample, dest);
        auto end = std::chrono::high_resolution_clock::now();
        auto delta = end - start;
        time = std::chrono::duration_cast<std::chrono::nanoseconds>(delta).count();
        results.push_back(time / 10e8);
    }

    timef = timef + time;
    printf("%.3f\n", timef / 10e9);
    return results;
}

std::vector<double> testMemTransfer() {
    std::vector<double> results;

    const size_t STEP_MB = 20 * 1024 * 1024 / sizeof(int);
    const size_t BLOCK_SIZE = 10 * 1024 * 1024 / sizeof(int);

    for (int i = 1; i <= 10; ++i) {
        size_t current_N = i * STEP_MB;

        try {
            std::vector<int> src(current_N, 107);
            std::vector<int> dst(current_N, 0);

            auto start = std::chrono::high_resolution_clock::now();

            for (size_t offset = 0; offset < current_N; offset += BLOCK_SIZE) {
                size_t size_to_copy = (offset + BLOCK_SIZE > current_N) ? (current_N - offset) : BLOCK_SIZE;
                memcpy(dst.data() + offset, src.data() + offset, size_to_copy * sizeof(int));
            }

            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> delta = end - start;

            results.push_back(delta.count());

        }
        catch (const std::bad_alloc&) {
            break;
        }
    }
    return results;
}



