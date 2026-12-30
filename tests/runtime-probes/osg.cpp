#include <osg/Group>
#include <osgDB/ReadFile>
#include <osgDB/WriteFile>
#include <osgText/Font>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <unistd.h>

void writeDds(const std::string& path)
{
    // One DXT1 block with a legacy DDS header in little-endian order.
    std::array<unsigned char, 136> data{};
    const auto set = [&data](size_t offset, uint32_t value) {
        for (unsigned byte = 0; byte < 4; ++byte)
            data[offset + byte] = static_cast<unsigned char>(value >> (8 * byte));
    };
    set(0, 0x20534444);
    set(4, 124);
    set(8, 0x81007);
    set(12, 4);
    set(16, 4);
    set(20, 8);
    set(76, 32);
    set(80, 4);
    set(84, 0x31545844);
    set(108, 0x1000);
    set(128, 0x07e0f800);
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), data.size());
}

int main()
{
    const auto stem = "/tmp/forge-osg-" + std::to_string(getpid());
    const auto ddsPath = stem + ".dds";
    writeDds(ddsPath);
    const auto dds = osgDB::readRefImageFile(ddsPath);
    const auto png = osgDB::readRefImageFile("resources/vfs/textures/omw/water_nm.png");
    if (!dds || dds->s() != 4 || dds->t() != 4 || !png || png->s() != 128 || png->t() != 128)
        return std::fprintf(stderr, "OSG DDS or PNG failed to decode\n"), 1;
    if (!osgText::readRefFontFile("resources/vfs/fonts/DejaVuLGCSansMono.ttf"))
        return std::fprintf(stderr, "OSG FreeType discovery failed\n"), 1;

    const auto jpg = stem + ".jpg";
    const auto scene = stem + ".osgt";
    osg::ref_ptr<osg::Image> rgb = new osg::Image;
    rgb->allocateImage(8, 6, 1, GL_RGB, GL_UNSIGNED_BYTE);
    std::fill_n(rgb->data(), rgb->getTotalSizeInBytes(), 127);
    if (!osgDB::writeImageFile(*rgb, jpg))
        return std::fprintf(stderr, "OSG JPEG encoder unavailable\n"), 1;
    const auto decoded = osgDB::readRefImageFile(jpg);
    if (!decoded || decoded->s() != 8 || decoded->t() != 6)
        return std::fprintf(stderr, "OSG JPEG decode failed\n"), 1;

    osg::ref_ptr<osg::Group> group = new osg::Group;
    group->setName("forge-runtime-fixture");
    if (!osgDB::writeNodeFile(*group, scene))
        return std::fprintf(stderr, "OSG serializer unavailable\n"), 1;
    const auto node = osgDB::readRefNodeFile(scene);
    if (!node || node->getName() != group->getName())
        return std::fprintf(stderr, "OSG serializer round trip failed\n"), 1;
    std::puts("PASS OSG DDS, PNG, JPEG, font and scene serializer");
}
