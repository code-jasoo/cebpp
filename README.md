# cebpp
A C++ library to convert EPUB files to CEB (Compressed Embedded Book) files, a compact format for [Oracle](link_to_oracle).
## What is cebpp?
cebpp is a library that I needed to make for my other project Oracle, a custom e-reader. The problem I encountered was limited storage for books, as I was limited to my 16 megabytes of flash. Some EPUBs can easily take up 10-20 megabytes of space, most of the bulk being contributed by images, which is not practical for an embedded project.

## What is a .ceb file?
The .ceb file format aims to solve this. The format follows a [WAD](https://doomwiki.org/wiki/WAD) inspired implementation with compressed lumps as well as images optimized for Oracle's display.

```mermaid
flowchart TD
    A[EPUB File] --> B[Extract EPUB Contents]
    B --> C[Parse XML with pugixml]
    C --> D[Format Chapter Text]
    C --> E[Extract Images]
    E --> F[Resize, Binarize and Dither]
    D --> G[Compress Text Lumps]
    F --> H[Compress Image Lumps]
    G --> I[Write CEB Binary]
    H --> I
```

.ceb is **NOT** a lossless conversion. Many parts of the .epub are ignored to reduce complexity in the codebase. For instance, inline images will not be properly formatted. This is subject to change however. Heres a list of whats supported so far and whats planned:

- [ ] Header metadata (i.e title, author)
- [ ] Spine and Table of Contents
- [ ] Paragraph Text Content
- [ ] Images

Note: Images are by default **centered** relative to screen width. Regular images or ornaments will render properly, but images within the text itself will be rendered as said.

## Usage
There is a [cebc.h](firmware/cebc.h) helper library to decode CEB files in memory.
## Specification

<u>**Fields are stored in little-endian byte order.**</u>

### File Stack
- Header
- Text Lump
- Image Lump
- Descriptor Table
- Segment Table

### Header
|Offset|Size|Description|
|------|----|-----------|
|0x00|4 bytes|Magic|
|0x04|4 bytes|Version|
|0x08|128 bytes|Title|
|0x88|64 bytes|Author|
|0xC8|4 bytes|Descriptor Table Offset|
|0xCC|4 bytes|Segment Table Offset|
|0xD0|2 bytes|Number of Segments|
|0xD2|4 bytes|Cover Image Offset|

### Descriptor
Every .xhtml file, essentially the spine of the file.
|Offset|Size|Description|
|------|----|-----------|
|0x00|4 bytes|Lump Offset|
|0x04|4 bytes|Compressed Length*|
|0x08|4 bytes|Decompressed Length*|
|0x0C|4 bytes|Segment Offset|
|0x0E|2 bytes|Number of segments|

### Image Header
|Offset|Size|Description|
|------|----|-----------|
|0x00|2 bytes|Width|
|0x02|2 bytes|Height|

### Segment
Text is segmented into style type, and images and additional header data such as chapter name is defined here.
|Offset|Size|Description|
|------|----|-----------|
|0x00|1 byte|Segment Type|
|0x01|2 bytes|Length|

|Hex|Type|
|---|----|
|0x00|Normal|
|0x01|Italic|
|0x02|Bold|
|0x03|Bold-Italic*|
|0x04|Strikethrough*|
|0x05|Underline*|
|0xFF|Image|
|0xFE|Header|

\* Is planned for future development.

## Rationale
EPUBs contain text styles such as *italics* or **bold** or even a combination of ***both***. In order to preserve stylizing, segments are used to label which parts of the text has a style applied. The idea is similar to wrapping certain text with a wrapper, i.e `Normal<The brown> Bold<fox> Normal<jumped over the> Italic<lazy dog> Normal<.>`. Using segments also allows storing images or even chapter metadata such as the chapter name with the segment types.

Each chapter lump will be compressed in order to save memory on the device. Compressing lumps separately also improves random access between chapters, as the reader only needs to decompress the chapter rather than the entire book.

## Credits
Uses `stb_image.h` from [nothings/stb](https://github.com/nothings/stb).