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

### Header
|Offset|Size|Description|
|------|----|-----------|
|0x00|4 bytes|Magic|
|0x04|4 bytes|Lump Count|
|0x08|4 bytes|Lump Table Offset|

### Lump Entry
|Offset|Size|Description|
|------|----|-----------|
|0x00|4 bytes|Lump Identifier|
|0x04|4 bytes|Lump Offset|
|0x08|4 bytes|Length|

## Credits
Uses `stb_image.h` from [nothings/stb](https://github.com/nothings/stb).