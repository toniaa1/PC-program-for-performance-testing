#pragma optimize( "", off )
#include <stdio.h>
#include <intrin.h>
#include <windows.h>
#include <iostream>
#include "benchmark.hpp"
#include <thread>
#include <atomic>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include "TCHAR.h"
#include <pdh.h>
#pragma comment(lib, "pdh.lib")



static float cpu_history[100] = { 0 };
static double last_update_time = 0;
static double current_cpu_val = 0;

long long resInt = 0, resFP = 0;
bool showSystemInfo = false;
bool is_testing;
bool results_ready = false;
std::vector<double> results, arith_results1, arith_results2;
std::atomic<bool> is_benchmarking_arith = false;

std::vector<double> compression_results; 
float compression_plot_data[5] = { 0.0f }; 
bool compressed = false;
const char* sample_labels[] = { "S1", "S2", "S3", "S4", "S5" };

std::vector<double> aes_results;
float aes_plot_data[10] = { 0.0f };
bool aes_done=false;

std::atomic<bool> is_benchmarking = false;
std::vector<double> async_results;
float progress = 0.0f;
std::vector<double> mem_scaling_results;

inline std::atomic<bool> is_calculating_score{ false };
static int system_score = 0;
static bool score_calculated = false;

static PDH_HQUERY cpuQuery;
static PDH_HCOUNTER cpuTotal;

void init() {
    PdhOpenQuery(NULL, NULL, &cpuQuery);
    PdhAddEnglishCounter(cpuQuery, L"\\Processor(_Total)\\% Processor Time", NULL, &cpuTotal);
    PdhCollectQueryData(cpuQuery);
}

double getCurrentValue() {
    PDH_FMT_COUNTERVALUE counterVal;

    PdhCollectQueryData(cpuQuery);

    PDH_STATUS status = PdhGetFormattedCounterValue(cpuTotal, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, NULL, &counterVal);

    if (status != ERROR_SUCCESS) return -1.0;
    return counterVal.doubleValue;
}

int CalculateSystemScore() {
    double score = 0;
    if (!results.empty()) {
        score += (results[4] + results[5]) * 0.00001; 
    }

    if (!aes_results.empty()) {
        double avg_aes = 0;
        for (double d : aes_results) avg_aes += d;
        avg_aes /= aes_results.size();
        score += (1.0 / avg_aes) * 500;
    }

    if (!mem_scaling_results.empty()) {
        double avg_mem = 0;
        for (double d : mem_scaling_results) avg_mem += d;
        avg_mem /= mem_scaling_results.size();
        score += (1.0 / avg_mem) * 200;
    }

    if (!compression_results.empty()) {
        double avg_comp = 0;
        for (double d : compression_results) avg_comp += d;
        avg_comp /= compression_results.size();
        score += (1.0 / avg_comp) * 300;
    }

    return (int)score;
}

int main() {

    std::string system_info = printinfo();
    
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(1024, 768, "C++ Benchmark Suite", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    //Initialize ImGui Context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();

    //Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
   
    init();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowSize(ImVec2(1000, 720), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(12, 12), ImGuiCond_FirstUseEver);

        ImGui::Begin("Dashboard");

        ImGui::Text("Select a benchmark:");
        ImGui::Separator();

        // System Info 
        ImGui::Columns(2, "InfoColumns", false); 
        ImGui::SetColumnWidth(0, 400.0f);

        // Column 1: Text Info
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "System Information:");
        ImGui::TextUnformatted(system_info.c_str());

        ImGui::NextColumn();

        // Column 2: CPU Graph
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "CPU Usage:");
        double current_time = glfwGetTime();

        // update CPU data  
        if (current_time - last_update_time > 1.0) {
            current_cpu_val = getCurrentValue();
            for (int i = 0; i < 99; i++) cpu_history[i] = cpu_history[i + 1];
            cpu_history[99] = (float)current_cpu_val;
            last_update_time = current_time;
        }

        char overlay[32];
        sprintf_s(overlay, "CPU: %.1f%%", current_cpu_val);
        ImGui::PlotLines("##CPU_Usage", cpu_history, 100, 0, overlay, 0.0f, 100.0f, ImVec2(-1, 80));

        ImGui::Columns(1); 
        ImGui::Separator();
                
        //arithmetic benchmark
        if (ImGui::Button("2. Run Arithmetic Benchmark", ImVec2(-1, 0)) && !is_benchmarking_arith) {
            is_benchmarking_arith = true;
            results_ready = false;

            results = arithm_op();

            std::thread([&]() {
                arith_results1 = testArithmeticOperationsInt();
                arith_results2 = testArithmeticOperationsFP();

                results_ready = true;
                is_benchmarking_arith = false;
                }).detach();
        }

        if (is_benchmarking_arith) {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Benchmarks in progress...");
            ImGui::SameLine();
            ImGui::TextDisabled("( %c )", "|/-\\"[(int)(ImGui::GetTime() * 10) % 4]);
        }

        if (results_ready) {



            ImGui::Separator();
            ImGui::TextColored(ImVec4(0, 1, 0, 1), "Arithmetic Summary:");
            ImGui::Text("Time per integer operation : % .3f ns, % .2f cycles\n", results[0], results[1]);
            ImGui::Text("Time per floating-point operation: %.3f ns, %.2f cycles\n", results[2], results[3]);
            ImGui::Text("IOPS: %.2f", results[4]);
            ImGui::Text("FLOPS: %.2f", results[5]);

            ImGui::Separator();
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Integer Fibonacci Scaling (O(n))");

            float int_data[10] = { 0 };
            float max_int = 0.001f;
            for (int i = 0; i < 10 && i < (int)arith_results1.size(); i++) {
                int_data[i] = (float)arith_results1[i];
                if (int_data[i] > max_int) max_int = int_data[i];
            }
            ImGui::PlotLines("##IntScaling", int_data, 10, 0, "Time (s)", 0.0f, max_int * 1.2f, ImVec2(0, 120));


            ImGui::Separator();
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "Matrix Multiplication Scaling (O(n^3))");

            float fp_data[10] = { 0 };
            float max_fp = 0.001f;

            for (int i = 0; i < 10 && i < (int)arith_results2.size(); i++) {
                fp_data[i] = (float)arith_results2[i];
                if (fp_data[i] > max_fp) max_fp = fp_data[i];
            }
            ImGui::PlotLines("##FPScaling", fp_data, 10, 0, "Time (s)", 0.0f, max_fp * 1.2f, ImVec2(0, 120));
        }
        
        ImGui::Separator();

        //AES benchmark
        if (ImGui::Button("3. Run AES Test", ImVec2(-1, 40)) && !is_benchmarking) {
            is_benchmarking = true;
            aes_done = false;
         
            std::thread([&]() {
                async_results = testAES(); 
                for (int i = 0; i < 10 && i < (int)async_results.size(); i++) {
                    aes_plot_data[i] = (float)async_results[i];
                }

                aes_done = true;
                is_benchmarking = false;
                }).detach();
        }

        if (is_benchmarking) {
            ImGui::Text("Benchmarking in progress...");
            ImGui::SameLine();
            ImGui::TextDisabled("( %c )", "|/-\\"[(int)(ImGui::GetTime() * 10) % 4]);
        }

        if (aes_done) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.5f, 1.0f), "AES Encryption Scaling (O(n) Linear Complexity)");
          
            float max_time = 0.0f;
            for (float f : aes_plot_data) if (f > max_time) max_time = f;

             
            ImGui::PlotLines("##AESGraph",
                aes_plot_data,
                10,
                0,
                "Time (Seconds)",
                0.0f,
                max_time * 1.1f, 
                ImVec2(0, 150));
            
            ImGui::Text("Size (MB): 10   20   30   40   50   60   70   80   90   100");

            if (ImGui::BeginTable("AESTable", 2, ImGuiTableFlags_Borders)) {
                ImGui::TableSetupColumn("Data Size");
                ImGui::TableSetupColumn("Execution Time");
                ImGui::TableHeadersRow();

                for (int i = 0; i < 10; i++) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%d MB", (i + 1) * 10);
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%.4f s", aes_plot_data[i]);
                }
                ImGui::EndTable();
            }
        }

        //compression
        if (ImGui::Button("4. Run Compression Batch", ImVec2(-1, 0))) {
            compression_results = testCompression();

            for (int i = 0; i < 5 && i < compression_results.size(); i++) {
                compression_plot_data[i] = (float)compression_results[i];
            }
            compressed = true;
        }

        if (compressed) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Compression Times: ");
            ImGui::PlotHistogram("##CompressionPlot",
                compression_plot_data,
                5,
                0,
                NULL,
                0.0f,
                1.0f, 
                ImVec2(0, 150));
            ImGui::Columns(5, "Labels", false);
            for (int i = 0; i < 5; i++) {
                ImGui::Text("%s", sample_labels[i]);
                ImGui::NextColumn();
            }
            ImGui::Columns(1);

            if (ImGui::TreeNode("View Raw Data")) {
                for (int i = 0; i < 5; i++) {
                    ImGui::BulletText("Sample %d: %.4f s", i + 1, compression_plot_data[i]);
                }
                ImGui::TreePop();
            }
        }

        //memory transfer
        if (ImGui::Button("5. Run Memory Scaling Test", ImVec2(-1, 0)) && !is_benchmarking) {
            is_benchmarking = true;
            std::thread([&]() {
                mem_scaling_results = testMemTransfer();
                is_benchmarking = false;
                }).detach();
        }

        if (!mem_scaling_results.empty()) {
            ImGui::TextColored(ImVec4(0, 1, 1, 1), "Memory Transfer Scaling (20MB - 200MB)");

            // Convert for plotting
            float mem_plot_data[10] = { 0 };
            float max_time = 0.0001f;
            for (int i = 0; i < 10 && i < (int)mem_scaling_results.size(); i++) {
                mem_plot_data[i] = (float)mem_scaling_results[i];
                if (mem_plot_data[i] > max_time) max_time = mem_plot_data[i];
            }

            ImGui::PlotLines("##MemGraph", mem_plot_data, 10, 0, "Seconds", 0.0f, max_time * 1.2f, ImVec2(0, 150));
            ImGui::Text("Size (MB): 20   40   60   80   100  120  140  160  180  200");
        }

        ImGui::Separator();

        //compute score
        ImGui::PushStyleColor(ImGuiCol_Button, (ImVec4)ImColor::HSV(0.6f, 0.6f, 0.6f));

        if (ImGui::Button("6. Compute Overall System Score", ImVec2(-1, 50)) && !is_calculating_score) {
            //at least one benchmark has ended
            if (results_ready || aes_done || compressed || !mem_scaling_results.empty()) {
                is_calculating_score = true;

                std::thread([&]() {

                    system_score = CalculateSystemScore();
                    score_calculated = true;
                    is_calculating_score = false;
                    }).detach();
            }
        }
        ImGui::PopStyleColor();

        //Loading 
        if (is_calculating_score) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1, 1, 0, 1), " Calculating...");
            ImGui::SameLine();
            // This creates the spinning animation based on time
            ImGui::TextDisabled("( %c )", "|/-\\"[(int)(ImGui::GetTime() * 10) % 4]);
        }

        if (score_calculated && !is_calculating_score) {
            ImGui::Spacing();
            ImGui::TextDisabled("The score is based on a weighted average of completed tests.");

            ImGui::SetWindowFontScale(2.0f);
            ImGui::TextColored(ImVec4(1, 0.8f, 0, 1), "SCORE: %d", system_score);
            ImGui::SetWindowFontScale(1.0f);

            if (system_score < 10000) ImGui::Text("Rank: Entry Level");
            else if (system_score < 50000) ImGui::Text("Rank: Mid-Range");
            else ImGui::Text("Rank: High Performance");
        }

        //quit
        ImGui::Separator();
        if (ImGui::Button("Quit Program", ImVec2(-1, 0))) {
            glfwSetWindowShouldClose(window, true);
        }
        ImGui::End();

        //Rendering
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // 5. Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}