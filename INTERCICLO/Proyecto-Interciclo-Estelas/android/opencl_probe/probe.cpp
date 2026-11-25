#include <CL/cl.h>
#include <android/log.h>
#include <android/native_activity.h>
#include <dlfcn.h>

#include <array>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr char tag[] = "EcoOpenCLProbe";

void check(cl_int status, const char* step) {
    if (status != CL_SUCCESS)
        throw std::runtime_error(std::string(step) + " status=" + std::to_string(status));
}

template <typename Function>
Function resolve(void* library, const char* name) {
    auto symbol = reinterpret_cast<Function>(dlsym(library, name));
    if (!symbol) throw std::runtime_error(std::string(name) + ": " + dlerror());
    return symbol;
}

#define RESOLVE(name) const auto name = resolve<decltype(&::name)>(library.get(), #name)
#define CHECK(call) check((call), #call)

void probe() {
    using Library = std::unique_ptr<void, decltype(&dlclose)>;
    Library library(dlopen("libOpenCL.so", RTLD_NOW | RTLD_LOCAL), dlclose);
    if (!library) throw std::runtime_error(dlerror());
    __android_log_print(ANDROID_LOG_INFO, tag, "dlopen(libOpenCL.so)=OK");

    RESOLVE(clGetPlatformIDs);
    RESOLVE(clGetPlatformInfo);
    RESOLVE(clGetDeviceIDs);
    RESOLVE(clGetDeviceInfo);
    RESOLVE(clCreateContext);
    RESOLVE(clReleaseContext);
    RESOLVE(clCreateCommandQueue);
    RESOLVE(clReleaseCommandQueue);
    RESOLVE(clCreateProgramWithSource);
    RESOLVE(clBuildProgram);
    RESOLVE(clGetProgramBuildInfo);
    RESOLVE(clReleaseProgram);
    RESOLVE(clCreateKernel);
    RESOLVE(clReleaseKernel);
    RESOLVE(clCreateBuffer);
    RESOLVE(clReleaseMemObject);
    RESOLVE(clSetKernelArg);
    RESOLVE(clEnqueueNDRangeKernel);
    RESOLVE(clEnqueueReadBuffer);
    RESOLVE(clGetEventProfilingInfo);
    RESOLVE(clReleaseEvent);

    cl_uint platformCount = 0;
    CHECK(clGetPlatformIDs(0, nullptr, &platformCount));
    __android_log_print(ANDROID_LOG_INFO, tag, "platforms=%u", platformCount);
    if (!platformCount) throw std::runtime_error("No hay plataformas OpenCL");
    std::vector<cl_platform_id> platforms(platformCount);
    CHECK(clGetPlatformIDs(platformCount, platforms.data(), nullptr));

    cl_device_id gpu = nullptr;
    for (auto platform : platforms) {
        std::array<char, 256> name{};
        CHECK(clGetPlatformInfo(platform, CL_PLATFORM_NAME, name.size(), name.data(), nullptr));
        cl_uint count = 0;
        cl_int status = clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 0, nullptr, &count);
        if (status != CL_DEVICE_NOT_FOUND) check(status, "clGetDeviceIDs GPU");
        __android_log_print(ANDROID_LOG_INFO, tag, "platform=%s gpus=%u", name.data(), count);
        if (!count) continue;
        std::vector<cl_device_id> devices(count);
        CHECK(clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, count, devices.data(), nullptr));
        if (!gpu) gpu = devices.front();
        for (auto device : devices) {
            std::array<char, 256> version{};
            cl_uint units = 0;
            size_t workGroup = 0;
            CHECK(clGetDeviceInfo(device, CL_DEVICE_NAME, name.size(), name.data(), nullptr));
            CHECK(clGetDeviceInfo(device, CL_DEVICE_VERSION, version.size(), version.data(), nullptr));
            CHECK(clGetDeviceInfo(device, CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(units), &units, nullptr));
            CHECK(clGetDeviceInfo(device, CL_DEVICE_MAX_WORK_GROUP_SIZE, sizeof(workGroup), &workGroup, nullptr));
            __android_log_print(ANDROID_LOG_INFO, tag, "gpu=%s version=%s units=%u maxGroup=%zu selected=%d",
                                name.data(), version.data(), units, workGroup, device == gpu);
        }
    }
    if (!gpu) throw std::runtime_error("No hay dispositivos de tipo CL_DEVICE_TYPE_GPU");

    cl_int status = 0;
    auto context = clCreateContext(nullptr, 1, &gpu, nullptr, nullptr, &status);
    check(status, "clCreateContext");
    std::unique_ptr<_cl_context, decltype(clReleaseContext)> keepContext(context, clReleaseContext);
    auto queue = clCreateCommandQueue(context, gpu, CL_QUEUE_PROFILING_ENABLE, &status);
    check(status, "clCreateCommandQueue");
    std::unique_ptr<_cl_command_queue, decltype(clReleaseCommandQueue)> keepQueue(queue, clReleaseCommandQueue);
    const char* source = "__kernel void sum(__global const int* a, __global const int* b, "
                         "__global int* c) { size_t i=get_global_id(0); c[i]=a[i]+b[i]; }";
    auto program = clCreateProgramWithSource(context, 1, &source, nullptr, &status);
    check(status, "clCreateProgramWithSource");
    std::unique_ptr<_cl_program, decltype(clReleaseProgram)> keepProgram(program, clReleaseProgram);
    status = clBuildProgram(program, 1, &gpu, nullptr, nullptr, nullptr);
    if (status != CL_SUCCESS) {
        size_t size = 0;
        if (clGetProgramBuildInfo(program, gpu, CL_PROGRAM_BUILD_LOG, 0, nullptr, &size) == CL_SUCCESS && size) {
            std::vector<char> log(size);
            if (clGetProgramBuildInfo(program, gpu, CL_PROGRAM_BUILD_LOG, size, log.data(), nullptr) == CL_SUCCESS)
                __android_log_print(ANDROID_LOG_ERROR, tag, "build: %s", log.data());
        }
        check(status, "clBuildProgram");
    }
    auto kernel = clCreateKernel(program, "sum", &status);
    check(status, "clCreateKernel");
    std::unique_ptr<_cl_kernel, decltype(clReleaseKernel)> keepKernel(kernel, clReleaseKernel);

    constexpr size_t count = 256;
    std::array<cl_int, count> a{}, b{}, output{};
    for (size_t i = 0; i < count; ++i) {
        a[i] = static_cast<cl_int>(3 * i);
        b[i] = 500 - static_cast<cl_int>(2 * i);
    }
    using Buffer = std::unique_ptr<_cl_mem, decltype(clReleaseMemObject)>;
    auto buffer = [&](cl_mem_flags flags, void* data) {
        auto memory = clCreateBuffer(context, flags, sizeof(output), data, &status);
        check(status, "clCreateBuffer");
        return Buffer(memory, clReleaseMemObject);
    };
    auto left = buffer(CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, a.data());
    auto right = buffer(CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, b.data());
    auto result = buffer(CL_MEM_WRITE_ONLY, nullptr);
    const cl_mem args[] = {left.get(), right.get(), result.get()};
    for (cl_uint i = 0; i < 3; ++i) CHECK(clSetKernelArg(kernel, i, sizeof(args[i]), &args[i]));
    cl_event event = nullptr;
    CHECK(clEnqueueNDRangeKernel(queue, kernel, 1, nullptr, &count, nullptr, 0, nullptr, &event));
    std::unique_ptr<_cl_event, decltype(clReleaseEvent)> keepEvent(event, clReleaseEvent);
    CHECK(clEnqueueReadBuffer(queue, result.get(), CL_TRUE, 0, sizeof(output), output.data(), 0, nullptr, nullptr));
    for (size_t i = 0; i < count; ++i) {
        if (output[i] != a[i] + b[i])
            throw std::runtime_error("Resultado incorrecto en índice " + std::to_string(i));
    }
    cl_ulong start = 0, end = 0;
    CHECK(clGetEventProfilingInfo(event, CL_PROFILING_COMMAND_START, sizeof(start), &start, nullptr));
    CHECK(clGetEventProfilingInfo(event, CL_PROFILING_COMMAND_END, sizeof(end), &end, nullptr));
    if (end < start) throw std::runtime_error("Marcas temporales OpenCL no monótonas");
    __android_log_print(ANDROID_LOG_INFO, tag, "PASS exact=%zu/%zu kernel_ns=%llu",
                        count, count, static_cast<unsigned long long>(end - start));
}
}

extern "C" void ANativeActivity_onCreate(ANativeActivity* activity, void*, size_t) {
    try {
        probe();
    } catch (const std::exception& problem) {
        __android_log_print(ANDROID_LOG_ERROR, tag, "FAIL %s", problem.what());
    }
    ANativeActivity_finish(activity);
}
