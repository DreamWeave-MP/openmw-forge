#include <al.h>
#include <alc.h>
#include <dlfcn.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <link.h>
#include <string_view>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    const bool alsa = std::string_view(argv[1]) == "alsa";
    if (alsa)
    {
        char config[] = "/tmp/forge-alsa-XXXXXX";
        const int fd = mkstemp(config);
        if (fd < 0 || close(fd) != 0 || setenv("ALSA_CONFIG_PATH", config, 1) != 0)
            return 1;
        std::ofstream(config) << "pcm.!default { type null }\n";
    }
    auto device = alcOpenDevice(nullptr);
    if (!device)
        return std::fprintf(stderr, "OpenAL could not open %s device\n", argv[1]), 1;
    auto context = alcCreateContext(device, nullptr);
    if (!context || !alcMakeContextCurrent(context))
        return std::fprintf(stderr, "OpenAL context unavailable\n"), 1;
    if (alsa)
    {
        auto library = dlopen("libasound.so.2", RTLD_NOLOAD | RTLD_NOW);
        link_map* object = nullptr;
        if (!library || dlinfo(library, RTLD_DI_LINKMAP, &object) != 0 || !object
            || std::string_view(object->l_name).rfind("/pkg/", 0) == 0)
            return std::fprintf(stderr, "OpenAL did not load host ALSA\n"), 1;
        std::printf("ALSA provider %s\n", object->l_name);
    }

    std::array<short, 4410> samples{};
    for (size_t i = 0; i < samples.size(); ++i)
        samples[i] = i % 100 < 50 ? 100 : -100;
    ALuint buffer = 0;
    ALuint source = 0;
    alGenBuffers(1, &buffer);
    alGenSources(1, &source);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), sizeof(samples), 44100);
    alSourcei(source, AL_BUFFER, buffer);
    alSourcePlay(source);
    const bool okay = alGetError() == AL_NO_ERROR;
    alSourceStop(source);
    alDeleteSources(1, &source);
    alDeleteBuffers(1, &buffer);
    alcMakeContextCurrent(nullptr);
    alcDestroyContext(context);
    alcCloseDevice(device);
    if (!okay)
        return std::fprintf(stderr, "OpenAL sample submission failed\n"), 1;
    std::printf("PASS OpenAL %s sample submission\n", argv[1]);
}
