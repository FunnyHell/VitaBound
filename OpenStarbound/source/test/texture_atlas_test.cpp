#include "StarTextureAtlas.hpp"

#include "gtest/gtest.h"

using namespace Star;

namespace {

// Atlas set that only records what the renderer would be asked to do.
class TestAtlasSet : public TextureAtlasSet<int> {
public:
  TestAtlasSet(unsigned cellSize, unsigned atlasNumCells) : TextureAtlasSet<int>(cellSize, atlasNumCells) {}

  int liveAtlases = 0;
  int nextAtlas = 0;
  size_t copies = 0;

protected:
  int createAtlasTexture(Vec2U const&, PixelFormat) override {
    ++liveAtlases;
    return nextAtlas++;
  }

  void destroyAtlasTexture(int const&) override {
    --liveAtlases;
  }

  void copyAtlasPixels(int const&, Vec2U const&, Image const&) override {
    ++copies;
  }
};

Image testImage(unsigned width, unsigned height) {
  return Image::filled({width, height}, Vec4B(10, 20, 30, 255), PixelFormat::RGBA32);
}

}

TEST(TextureAtlasTest, ImageSizeWithoutKeptImages) {
  for (bool keepImages : {true, false}) {
    TestAtlasSet atlasSet(16, 4);
    atlasSet.setKeepImages(keepImages);

    auto bordered = atlasSet.addTexture(testImage(20, 7), true);
    auto plain = atlasSet.addTexture(testImage(5, 9), false);

    EXPECT_EQ(bordered->imageSize(), Vec2U(20, 7));
    EXPECT_EQ(plain->imageSize(), Vec2U(5, 9));
    EXPECT_EQ(bordered->atlasTextureCoordinates().size(), Vec2U(20, 7));
    EXPECT_EQ(plain->atlasTextureCoordinates().size(), Vec2U(5, 9));
  }
}

TEST(TextureAtlasTest, CompressionWithoutKeptImagesOnlyFreesEmptyAtlases) {
  TestAtlasSet atlasSet(16, 2);
  atlasSet.setKeepImages(false);

  // Each 30x30 image (+2 border) takes all four cells of a 2x2 atlas.
  auto a = atlasSet.addTexture(testImage(30, 30));
  auto b = atlasSet.addTexture(testImage(30, 30));
  auto c = atlasSet.addTexture(testImage(10, 10));
  EXPECT_EQ(atlasSet.totalAtlases(), 3u);
  EXPECT_EQ(atlasSet.liveAtlases, 3);

  size_t copiesBefore = atlasSet.copies;
  atlasSet.freeTexture(b);
  atlasSet.compressionPass();
  // The emptied atlas is destroyed, nothing is re-uploaded.
  EXPECT_EQ(atlasSet.totalAtlases(), 2u);
  EXPECT_EQ(atlasSet.liveAtlases, 2);
  EXPECT_EQ(atlasSet.copies, copiesBefore);
  EXPECT_FALSE(a->expired());
  EXPECT_FALSE(c->expired());
  EXPECT_TRUE(b->expired());
}

TEST(TextureAtlasTest, CompressionWithKeptImagesMovesTextures) {
  TestAtlasSet atlasSet(16, 2);

  // 10x10 (+2 border) takes one cell, so four of them fill a 2x2 atlas and the
  // fifth goes to a second atlas.
  List<TestAtlasSet::TextureHandle> small;
  for (int i = 0; i < 4; ++i)
    small.append(atlasSet.addTexture(testImage(10, 10)));
  auto b = atlasSet.addTexture(testImage(10, 10));
  EXPECT_EQ(atlasSet.totalAtlases(), 2u);
  auto a = small[0];
  EXPECT_NE(a->atlasTexture(), b->atlasTexture());

  // Leave one texture in each atlas, compression should merge them by
  // re-uploading the kept image of one of them.
  for (int i = 1; i < 4; ++i)
    atlasSet.freeTexture(small[i]);
  size_t copiesBefore = atlasSet.copies;
  atlasSet.compressionPass();
  EXPECT_EQ(atlasSet.totalAtlases(), 1u);
  EXPECT_GT(atlasSet.copies, copiesBefore);
  EXPECT_EQ(a->atlasTexture(), b->atlasTexture());
  EXPECT_EQ(a->imageSize(), Vec2U(10, 10));
  EXPECT_EQ(b->imageSize(), Vec2U(10, 10));
}
