# Tiled TIFF maps

The TIFF parser returns a tile map for georeferenced tiled TIFFs when a parser
list is available and an image list was not explicitly requested. Tiles are
read on demand; reduced-resolution TIFF directories are used as map levels.

The tile-map path supports north-up, contiguous unsigned 8- or 16-bit
grayscale and RGB tiles, 8-bit palette tiles, and uncompressed, LZW, Deflate,
PackBits, and 8-bit JPEG compression. It does not support separate sample
planes, rotated transforms, or other sample types and bit depths. TIFFs
without embedded georeferencing continue through the existing image parser.

Run the focused test from `build/Linux_dbg_x64` with `smake TIFFTileMapTest`
and `./bin/TIFFTileMapTest`. A georeferenced sample can also be checked with
`./bin/TIFFTileMapTest /path/to/1963.tif sample`.
