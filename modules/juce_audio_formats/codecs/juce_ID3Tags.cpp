/*
  ==============================================================================

   This file is part of the JUCE framework.
   Copyright (c) Raw Material Software Limited

   JUCE is an open source framework subject to commercial or open source
   licensing.

   By downloading, installing, or using the JUCE framework, or combining the
   JUCE framework with any other source code, object code, content or any other
   copyrightable work, you agree to the terms of the JUCE End User Licence
   Agreement, and all incorporated terms including the JUCE Privacy Policy and
   the JUCE Website Terms of Service, as applicable, which will bind you. If you
   do not agree to the terms of these agreements, we will not license the JUCE
   framework to you, and you must discontinue the installation or download
   process and cease use of the JUCE framework.

   JUCE End User Licence Agreement: https://juce.com/legal/juce-9-licence/
   JUCE Privacy Policy: https://juce.com/juce-privacy-policy
   JUCE Website Terms of Service: https://juce.com/juce-website-terms-of-service/

   Or:

   You may also use this code under the terms of the AGPLv3:
   https://www.gnu.org/licenses/agpl-3.0.en.html

   THE JUCE FRAMEWORK IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL
   WARRANTIES, WHETHER EXPRESSED OR IMPLIED, INCLUDING WARRANTY OF
   MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE, ARE DISCLAIMED.

  ==============================================================================
*/

namespace juce
{

const StringArray& ID3Tags::getV1()
{
    static const StringArray keys { v1::title, v1::artist, v1::album, v1::year, v1::comment, v1::track, v1::genre };
    return keys;
}

const StringArray& ID3Tags::getV1Enhanced()
{
    static const StringArray keys { v1Enhanced::title2, v1Enhanced::artist2, v1Enhanced::album2,
                                    v1Enhanced::speed, v1Enhanced::startTime, v1Enhanced::endTime };
    return keys;
}

const StringArray& ID3Tags::getV2dot2()
{
    using namespace v22;
    static const StringArray keys { album, albumArtistSortOrder, albumSortOrder, artist, artistURL, band, beatsPerMinute,
                                    comment, commercialURL, compilation, composer, composerSortOrder, conductor, copyright,
                                    copyrightURL, date, encodedBy, encoderSettings, fileType, fileURL, genre, grouping,
                                    initialKey, interpretedBy, involvedPeople, ISRC, iTunesU, language, length, lyricist,
                                    lyrics, media, originalAlbum, originalArtist, originalFileName, originalLyricist,
                                    originalReleaseYear, partOfSet, performerSortOrder, picture, playCounter, playlistDelay,
                                    podcast, popularimeter, publisher, publisherURL, recordingDates, relativeVolumeAdjustment,
                                    size, sourceURL, subtitle, synchronisedLyrics, time, title, titleSortOrder, track,
                                    userDefinedText, userDefinedURL, year };
    return keys;
}

const StringArray& ID3Tags::getV2dot3()
{
    using namespace v23;
    static const StringArray keys { album, albumArtistSortOrder, albumSortOrder, artist, artistURL, band, beatsPerMinute,
                                    comment, commercialURL, compilation, composer, composerSortOrder, conductor, copyright,
                                    copyrightURL, date, encodedBy, encoderSettings, fileOwner, fileType, fileURL, genre,
                                    grouping, initialKey, internetRadioStationName, internetRadioStationOwner,
                                    internetRadioStationURL, interpretedBy, involvedPeople, ISRC, iTunesU, language, length,
                                    lyricist, lyrics, media, musicCDIdentifier, olympusDSS, originalAlbum, originalArtist,
                                    originalFileName, originalLyricist, originalReleaseTime, originalReleaseYear, ownership,
                                    partOfSet, paymentURL, performerSortOrder, picture, playCounter, playlistDelay, podcast,
                                    podcastCategory, podcastDescription, podcastID, podcastKeywords, podcastURL, popularimeter,
                                    privateInfo, publisher, publisherURL, recordingDates, size, sourceURL, subtitle,
                                    synchronisedLyrics, termsOfUse, time, title, titleSortOrder, track, userDefinedText,
                                    userDefinedURL, year };
    return keys;
}

const StringArray& ID3Tags::getV2dot4()
{
    using namespace v24;
    static const StringArray keys { albumSortOrder, encodingTime, involvedPeople, mood, musicianCredits,
                                    originalReleaseTime, performerSortOrder, producedNotice, recordingTime,
                                    relativeVolumeAdjustment, releaseTime, setSubtitle, taggingTime, titleSortOrder };
    return keys;
}

bool ID3Tags::isID3Tag (StringRef key)
{
    if (key.isEmpty())
        return false;

    for (const auto* list : { &getV1(), &getV1Enhanced(), &getV2dot2(), &getV2dot3(), &getV2dot4() })
        if (list->contains (key))
            return true;

    return false;
}

//==============================================================================
namespace detail::ID3
{

/** Maximum complete tag size, including its header and any footer. */
inline constexpr size_t maxTagSize = 16 * 1024 * 1024;

inline constexpr size_t headerSize = 10;

inline uint32 readSyncsafe (const uint8* d)
{
    return ((uint32) (d[0] & 0x7f) << 21) | ((uint32) (d[1] & 0x7f) << 14) | ((uint32) (d[2] & 0x7f) << 7) | (uint32) (d[3] & 0x7f);
}

inline bool isSyncsafe (const uint8* d)
{
    return ((d[0] | d[1] | d[2] | d[3]) & 0x80) == 0;
}

inline uint32 readBigEndian (const uint8* d, int numBytes)
{
    uint32 result = 0;

    for (int i = 0; i < numBytes; ++i)
        result = (result << 8) | d[i];

    return result;
}

/** Returns the total size of the ID3v2 tag starting with this 10-byte header, including
    the header and any footer, or 0 if the header is not a valid ID3v2 header.
*/
inline size_t getV2TagSize (const uint8* header)
{
    if (std::memcmp (header, "ID3", 3) != 0 || header[3] < 2 || header[3] > 4 || header[4] == 0xff || ! isSyncsafe (header + 6))
        return 0;

    const auto hasFooter = header[3] == 4 && (header[5] & 0x10) != 0;
    return headerSize + readSyncsafe (header + 6) + (hasFooter ? headerSize : 0);
}

inline std::vector<uint8> removeUnsynchronisation (const uint8* d, size_t size)
{
    std::vector<uint8> result;
    result.reserve (size);

    for (size_t i = 0; i < size; ++i)
    {
        result.push_back (d[i]);

        if (d[i] == 0xff && i + 1 < size && d[i + 1] == 0)
            ++i;
    }

    return result;
}

inline String decodeLatin1 (const uint8* d, size_t size)
{
    std::vector<juce_wchar> chars (d, d + size);
    chars.push_back (0);
    return String (CharPointer_UTF32 (chars.data()));
}

inline String decodeUTF16 (const uint8* d, size_t size, bool bigEndian)
{
    if (size >= 2 && ((d[0] == 0xff && d[1] == 0xfe) || (d[0] == 0xfe && d[1] == 0xff)))
    {
        bigEndian = d[0] == 0xfe;
        d += 2;
        size -= 2;
    }

    const auto unitAt = [&] (size_t i) { return (uint32) (bigEndian ? (d[i] << 8) | d[i + 1] : d[i] | (d[i + 1] << 8)); };

    std::vector<juce_wchar> chars;
    chars.reserve (size / 2 + 1);

    for (size_t i = 0; i + 1 < size; i += 2)
    {
        const auto unit = unitAt (i);

        if (unit >= 0xd800 && unit < 0xdc00 && i + 3 < size)
        {
            const auto low = unitAt (i + 2);

            if (low >= 0xdc00 && low < 0xe000)
            {
                chars.push_back ((juce_wchar) (0x10000 + ((unit - 0xd800) << 10) + (low - 0xdc00)));
                i += 2;
                continue;
            }
        }

        chars.push_back (unit >= 0xd800 && unit < 0xe000 ? (juce_wchar) 0xfffd : (juce_wchar) unit);
    }

    chars.push_back (0);
    return String (CharPointer_UTF32 (chars.data()));
}

inline size_t getTerminatorSize (uint8 encoding)
{
    return encoding == 1 || encoding == 2 ? 2 : 1;
}

/** Returns the offset of the first string terminator for the encoding, or size if there is none. */
inline size_t findTerminator (uint8 encoding, const uint8* d, size_t size)
{
    const auto step = getTerminatorSize (encoding);

    for (size_t i = 0; i + step <= size; i += step)
        if (d[i] == 0 && (step == 1 || d[i + 1] == 0))
            return i;

    return size;
}

/** Decodes a length-delimited string without reading past its buffer. */
inline String decodeString (uint8 encoding, const uint8* d, size_t size)
{
    switch (encoding)
    {
        case 0:  return decodeLatin1 (d, size);
        case 1:  return decodeUTF16 (d, size, false);
        case 2:  return decodeUTF16 (d, size, true);
        case 3:
        {
            const auto* text = reinterpret_cast<const char*> (d);

            if (CharPointer_UTF8::isValidString (text, (int) size))
                return String::fromUTF8 (text, (int) size);

            // String conversion may look ahead when the final UTF-8 character is incomplete.
            std::vector<uint8> padded (d, d + size);
            padded.resize (size + 4, 0);
            return String::fromUTF8 (reinterpret_cast<const char*> (padded.data()), (int) size);
        }
        default: return {};
    }
}

/** Splits terminated strings, dropping a final empty string. */
inline StringArray decodeStrings (uint8 encoding, const uint8* d, size_t size)
{
    StringArray result;

    for (size_t pos = 0; pos < size;)
    {
        const auto length = findTerminator (encoding, d + pos, size - pos);
        result.add (decodeString (encoding, d + pos, length));
        pos += length + getTerminatorSize (encoding);
    }

    return result;
}

inline String joinNonEmpty (const StringArray& strings, int start)
{
    StringArray values;

    for (int i = start; i < strings.size(); ++i)
        if (strings[i].isNotEmpty())
            values.add (strings[i]);

    return values.joinIntoString ("; ");
}

/** Adds a length-delimited text, URL, or comment frame to a reader's metadata. */
inline void addFrame (const String& id, const uint8* d, size_t size, MetadataAccumulator& metadata)
{
    const auto add = [&metadata] (const String& key, const String& value)
    {
        if (key.isNotEmpty() && value.isNotEmpty())
            metadata.add (key, value);
    };

    const auto isUserDefined = id == "TXXX" || id == "TXX" || id == "WXXX" || id == "WXX";

    if (size == 0)
        return;

    if (id[0] == 'T')
    {
        const auto strings = decodeStrings (d[0], d + 1, size - 1);

        if (isUserDefined)
            add (strings[0].isNotEmpty() ? strings[0] : id, joinNonEmpty (strings, 1));
        else
            add (id, joinNonEmpty (strings, 0));
    }
    else if (id == "COMM" || id == "COM")
    {
        if (size < 4)
            return;

        const auto strings = decodeStrings (d[0], d + 4, size - 4);

        if (strings.size() > 1 && strings[0].isEmpty())
            add (id, strings[1]);
    }
    else if (id[0] == 'W')
    {
        if (isUserDefined)
        {
            const auto encoding = d[0];
            const auto descriptionSize = findTerminator (encoding, d + 1, size - 1);
            const auto description = decodeString (encoding, d + 1, descriptionSize);
            const auto urlStart = jmin (size, 1 + descriptionSize + getTerminatorSize (encoding));
            const auto url = d + urlStart;

            add (description.isNotEmpty() ? description : id, decodeLatin1 (url, findTerminator (0, url, size - urlStart)));
        }
        else
        {
            add (id, decodeLatin1 (d, findTerminator (0, d, size)));
        }
    }
}

/** Reads the text, URL, and comment frames of a complete ID3v2.2, 2.3, or 2.4 tag,
    including its header, into a reader's metadata.
*/
inline void parseV2Frames (const uint8* data, size_t size, MetadataAccumulator& metadata)
{
    if (size < headerSize)
        return;

    const auto tagSize = getV2TagSize (data);

    if (tagSize == 0 || tagSize > maxTagSize)
        return;

    const auto version = data[3];
    const auto tagFlags = data[5];
    const auto tagUnsynchronised = (tagFlags & 0x80) != 0;

    if (version == 2 && (tagFlags & 0x40) != 0)
        return; // ID3v2.2 compression has no defined scheme

    const auto bodySize = jmin ((size_t) readSyncsafe (data + 6), size - headerSize);
    std::vector<uint8> unsynchronisedBody;
    Span<const uint8> body { data + headerSize, bodySize };

    if (tagUnsynchronised && version < 4)
    {
        unsynchronisedBody = removeUnsynchronisation (body.data(), body.size());
        body = unsynchronisedBody;
    }
    size_t pos = 0;

    const auto isFrameIDChar = [] (uint8 c) { return CharacterFunctions::isUpperCase ((juce_wchar) c) || CharacterFunctions::isDigit ((juce_wchar) c); };

    if (version > 2 && (tagFlags & 0x40) != 0)
    {
        if (body.size() < 4)
            return;

        // Some taggers set the extended header flag without writing one, so the first frame follows directly.
        if (! std::all_of (body.begin(), body.begin() + 4, isFrameIDChar))
            pos = version == 3 ? (size_t) readBigEndian (body.data(), 4) + 4 : (size_t) readSyncsafe (body.data());
    }

    const auto idLength = version == 2 ? 3 : 4;
    const auto frameHeaderSize = version == 2 ? (size_t) 6 : (size_t) 10;

    while (pos <= body.size() && body.size() - pos >= frameHeaderSize)
    {
        const auto* header = body.data() + pos;

        String id;

        for (int i = 0; i < idLength; ++i)
        {
            if (! isFrameIDChar (header[i]))
                return; // padding, or the end of valid frames

            id += (juce_wchar) header[i];
        }

        const auto frameSize = (size_t) (version == 2 ? readBigEndian (header + 3, 3)
                                       : version == 3 || ! isSyncsafe (header + 4) ? readBigEndian (header + 4, 4)
                                       : readSyncsafe (header + 4));
        const auto frameFlags = version == 2 ? 0 : header[9];

        pos += frameHeaderSize;

        if (frameSize > body.size() - pos)
            return;

        const auto* payload = body.data() + pos;
        auto payloadSize = frameSize;
        pos += frameSize;

        if (id[0] != 'T' && id[0] != 'W' && id != "COMM" && id != "COM")
            continue;

        auto skip = [&] (size_t n) { const auto s = jmin (n, payloadSize); payload += s; payloadSize -= s; };
        auto unsynchronised = false;

        if (version == 3)
        {
            if ((frameFlags & 0xc0) != 0)
                continue; // compressed or encrypted

            if ((frameFlags & 0x20) != 0)
                skip (1);
        }
        else if (version == 4)
        {
            if ((frameFlags & 0x0c) != 0)
                continue; // compressed or encrypted

            if ((frameFlags & 0x40) != 0)
                skip (1);

            if ((frameFlags & 0x01) != 0)
                skip (4);

            unsynchronised = tagUnsynchronised || (frameFlags & 0x02) != 0;
        }

        if (unsynchronised)
        {
            const auto frame = removeUnsynchronisation (payload, payloadSize);
            addFrame (id, frame.data(), frame.size(), metadata);
        }
        else
        {
            addFrame (id, payload, payloadSize, metadata);
        }
    }
}

inline void parseV2 (const uint8* data, size_t size, StringPairArray& metadata)
{
    MetadataAccumulator fields (metadata);
    parseV2Frames (data, size, fields);
    fields.copyTo (metadata);
}

inline String readV1Field (const uint8* d, size_t size)
{
    return decodeLatin1 (d, findTerminator (0, d, size)).trimEnd();
}

/** Reads an ID3v1 tag, and any ID3v1 enhanced tag before it, from the end of the data. */
inline void parseV1 (const uint8* data, size_t size, StringPairArray& metadata)
{
    constexpr size_t v1Size = 128, enhancedSize = 227;

    if (size < v1Size)
        return;

    const auto* tag = data + size - v1Size;

    if (std::memcmp (tag, "TAG", 3) != 0)
        return;

    const auto add = [&metadata] (const char* key, const String& value)
    {
        if (value.isNotEmpty())
            appendMetadataValue (metadata, key, value);
    };

    const auto hasTrack = tag[125] == 0 && tag[126] != 0;

    add (ID3Tags::v1::title,   readV1Field (tag + 3, 30));
    add (ID3Tags::v1::artist,  readV1Field (tag + 33, 30));
    add (ID3Tags::v1::album,   readV1Field (tag + 63, 30));
    add (ID3Tags::v1::year,    readV1Field (tag + 93, 4));
    add (ID3Tags::v1::comment, readV1Field (tag + 97, hasTrack ? 28 : 30));

    if (hasTrack)
        add (ID3Tags::v1::track, String ((int) tag[126]));

    if (tag[127] != 0xff)
        add (ID3Tags::v1::genre, String ((int) tag[127]));

    if (size < v1Size + enhancedSize)
        return;

    const auto* enhanced = tag - enhancedSize;

    if (std::memcmp (enhanced, "TAG+", 4) != 0)
        return;

    add (ID3Tags::v1Enhanced::title2,    readV1Field (enhanced + 4, 60));
    add (ID3Tags::v1Enhanced::artist2,   readV1Field (enhanced + 64, 60));
    add (ID3Tags::v1Enhanced::album2,    readV1Field (enhanced + 124, 60));

    if (enhanced[184] != 0)
        add (ID3Tags::v1Enhanced::speed, String ((int) enhanced[184]));

    add (ID3Tags::v1Enhanced::startTime, readV1Field (enhanced + 215, 6));
    add (ID3Tags::v1Enhanced::endTime,   readV1Field (enhanced + 221, 6));
}

/** Reads any ID3v1 tag at the end of a seekable stream, restoring the stream position. */
inline void readV1FromEndOfStream (InputStream& stream, StringPairArray& metadata)
{
    constexpr size_t maxV1Size = 128 + 227;
    const auto total = stream.getTotalLength();

    if (total < 128)
        return;

    const auto originalPosition = stream.getPosition();
    const auto numBytes = (int) jmin (total, (int64) maxV1Size);
    std::array<uint8, maxV1Size> buffer;

    if (stream.setPosition (total - numBytes) && stream.read (buffer.data(), (int) numBytes) == (int) numBytes)
        parseV1 (buffer.data(), (size_t) numBytes, metadata);

    stream.setPosition (originalPosition);
}

inline void addLegacyAliases (StringPairArray& metadata)
{
    addLegacyMetadataAliases (metadata, &LegacyMetadataKey::id3v24, &LegacyMetadataKey::id3v23,
                              &LegacyMetadataKey::id3v22, &LegacyMetadataKey::id3v1);
}

//==============================================================================
inline bool isWritableV24Frame (const String& key)
{
    if (key.length() != 4 || ! (ID3Tags::getV2dot3().contains (key) || ID3Tags::getV2dot4().contains (key)))
        return false;

    return key == ID3Tags::v23::comment
        || (key[0] == 'T' && key != ID3Tags::v23::userDefinedText)
        || (key[0] == 'W' && key != ID3Tags::v23::userDefinedURL);
}

struct FramesToWrite
{
    std::vector<std::pair<String, String>> frames;      // frame ID and value
    std::vector<std::pair<String, String>> userDefined; // TXXX description and value
};

/** Selects the frames to write from writer metadata, sorted by ID or description.

    ID3v2.3 and ID3v2.4 text, URL, and comment frame IDs are written as those frames;
    legacy keys are written as their ID3v2.4 frame unless the map already holds it.
    If includeUserDefinedFrames is true, any other key is written as a TXXX frame
    using the key as its description. Empty values are skipped.
*/
inline FramesToWrite getFramesToWrite (const std::unordered_map<String, String>& metadata, bool includeUserDefinedFrames)
{
    FramesToWrite result;
    auto& [frames, userDefined] = result;

    for (const auto& [key, value] : metadata)
    {
        if (value.isEmpty())
            continue;

        if (isWritableV24Frame (key))
            frames.emplace_back (key, value);
        else if (const auto* legacy = findLegacyMetadataKey (key))
        {
            if (! hasMetadataValue (metadata, legacy->id3v24, false))
                frames.emplace_back (legacy->id3v24, value);
        }
        else if (includeUserDefinedFrames)
            userDefined.emplace_back (key, value);
    }

    std::sort (frames.begin(), frames.end());
    std::sort (userDefined.begin(), userDefined.end());
    return result;
}

/** Converts obsolete date frames for v2.4 only; LAME still receives its original frame IDs.
    Dates that cannot be represented losslessly are retained as user-defined text.
*/
inline void normaliseV24Dates (FramesToWrite& selected, const std::unordered_map<String, String>& metadata)
{
    auto& frames = selected.frames;
    auto& userDefined = selected.userDefined;

    if (std::none_of (frames.begin(), frames.end(), [] (const auto& frame)
        {
            return frame.first == "TYER" || frame.first == "TDAT" || frame.first == "TIME"
                || frame.first == "TORY" || frame.first == "TRDA";
        }))
        return;

    const auto valueFor = [&] (const char* id)
    {
        const auto it = metadata.find (id);
        return it != metadata.end() ? it->second : String{};
    };

    const auto year = valueFor ("TYER");
    const auto date = valueFor ("TDAT");
    const auto time = valueFor ("TIME");
    const auto hasRecordingTime = valueFor ("TDRC").isNotEmpty();
    const auto isDigits = [] (const String& s) { return s.length() == 4 && s.containsOnly ("0123456789"); };
    const auto validYear = isDigits (year) && year.getIntValue() > 0;
    const auto month = date.substring (2).getIntValue();
    const auto day = date.substring (0, 2).getIntValue();
    constexpr int daysInMonth[] { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    const auto y = year.getIntValue();
    const auto leapYear = y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
    const auto validDate = validYear && isDigits (date) && month >= 1 && month <= 12
                       && day >= 1 && day <= daysInMonth[month - 1] + (month == 2 && leapYear ? 1 : 0);
    const auto validTime = validDate && isDigits (time) && time.substring (0, 2).getIntValue() < 24
                       && time.substring (2).getIntValue() < 60;

    String recordingTime, originalReleaseTime;

    if (! hasRecordingTime && validYear)
    {
        recordingTime = year;

        if (validDate)
            recordingTime += "-" + date.substring (2) + "-" + date.substring (0, 2);

        if (validTime)
            recordingTime += "T" + time.substring (0, 2) + ":" + time.substring (2);
    }

    frames.erase (std::remove_if (frames.begin(), frames.end(), [&] (const auto& frame)
    {
        const auto& [id, value] = frame;

        if (id == "TDRC" && recordingTime.isNotEmpty())
            return true; // replace a legacy alias with the complete v2.3 date

        if (id == "TYER" || id == "TDAT" || id == "TIME")
        {
            if (! hasRecordingTime && ! ((id == "TYER" && validYear)
                                      || (id == "TDAT" && validDate)
                                      || (id == "TIME" && validTime)))
                userDefined.emplace_back (id, value);

            return true;
        }

        if (id == "TORY")
        {
            if (valueFor ("TDOR").isEmpty())
            {
                if (isDigits (value))
                    originalReleaseTime = value;
                else
                    userDefined.emplace_back (id, value);
            }

            return true;
        }

        if (id == "TRDA")
        {
            userDefined.emplace_back (id, value);
            return true;
        }

        return false;
    }), frames.end());

    if (recordingTime.isNotEmpty())
        frames.emplace_back ("TDRC", recordingTime);

    if (originalReleaseTime.isNotEmpty())
        frames.emplace_back ("TDOR", originalReleaseTime);

    std::sort (frames.begin(), frames.end());
    std::sort (userDefined.begin(), userDefined.end());
}

/** Returns nullopt if the complete tag exceeds maxTagSize, or an empty block if no tags were selected. */
inline std::optional<MemoryBlock> createV24Tag (const std::unordered_map<String, String>& metadata, bool includeUserDefinedFrames)
{
    auto selected = getFramesToWrite (metadata, includeUserDefinedFrames);
    normaliseV24Dates (selected, metadata);
    const auto& [frames, userDefined] = selected;

    if (frames.empty() && userDefined.empty())
        return MemoryBlock{};

    size_t bodySize = 0;
    const auto addSize = [&] (size_t payloadSize)
    {
        if (bodySize > maxTagSize - 2 * headerSize || payloadSize > maxTagSize - 2 * headerSize - bodySize)
            return false;

        bodySize += headerSize + payloadSize;
        return true;
    };

    for (const auto& [id, value] : frames)
        if (! addSize (std::strlen (value.toRawUTF8()) + (id[0] == 'W' ? 0u : id == "COMM" ? 5u : 1u)))
            return std::nullopt;

    for (const auto& [description, value] : userDefined)
        if (! addSize (2 + std::strlen (description.toRawUTF8()) + std::strlen (value.toRawUTF8())))
            return std::nullopt;

    MemoryBlock result (headerSize + bodySize);
    MemoryOutputStream tag (result.getData(), result.getSize());

    const auto writeSyncsafe = [] (MemoryOutputStream& out, size_t value)
    {
        for (int shift = 21; shift >= 0; shift -= 7)
            out.writeByte ((char) ((value >> shift) & 0x7f));
    };

    tag.write ("ID3\x04\x00\x00", 6);
    writeSyncsafe (tag, bodySize);

    const auto writeFrame = [&] (const String& id, const MemoryOutputStream& payload)
    {
        tag.write (id.toRawUTF8(), 4);
        writeSyncsafe (tag, payload.getDataSize());
        tag.writeShort (0);
        tag << payload;
    };

    for (const auto& [id, value] : frames)
    {
        MemoryOutputStream payload;

        if (id[0] == 'W')
        {
            payload << value.toRawUTF8();
        }
        else
        {
            payload.writeByte (3); // UTF-8

            if (id == ID3Tags::v23::comment)
            {
                payload.write ("XXX", 4); // unknown language, then an empty description
            }

            payload << value.toRawUTF8();
        }

        writeFrame (id, payload);
    }

    for (const auto& [description, value] : userDefined)
    {
        MemoryOutputStream payload;
        payload.writeByte (3);
        payload << description.toRawUTF8();
        payload.writeByte (0);
        payload << value.toRawUTF8();
        writeFrame (ID3Tags::v23::userDefinedText, payload);
    }

    jassert ((size_t) tag.getPosition() == result.getSize());
    return result;
}

} // namespace detail::ID3
} // namespace juce

//==============================================================================
#if JUCE_UNIT_TESTS

namespace juce
{

class ID3TagsTests final : public UnitTest
{
public:
    ID3TagsTests()  : UnitTest ("ID3 tag tests", UnitTestCategories::audio) {}

    void runTest() override
    {
        beginTest ("ID3v2.2 frames are read, with legacy keys");
        {
            const auto metadata = parse (tag (2, 0, cat (frame (2, "TT2", cat ({ 0 }, text ("Title"))),
                                                         frame (2, "TP1", cat ({ 0 }, text ("Artist"))),
                                                         frame (2, "COM", cat ({ 0 }, text ("eng"), { 0 }, text ("Comment"))))));

            expectEquals (metadata["TT2"], String ("Title"));
            expectEquals (metadata["TP1"], String ("Artist"));
            expectEquals (metadata["COM"], String ("Comment"));
            expectEquals (metadata["id3title"], String ("Title"));
            expectEquals (metadata["id3artist"], String ("Artist"));
            expectEquals (metadata["id3comment"], String ("Comment"));
        }

        beginTest ("ID3v2.3 text encodings, user-defined frames, comments, and URLs");
        {
            const auto metadata = parse (tag (3, 0, cat (frame (3, "TIT2", cat ({ 0 }, text ("Caf\xe9"))),
                                                         frame (3, "TPE1", { 1, 0xff, 0xfe, 'A', 0, 0x3d, 0xd8, 0x00, 0xde }),
                                                         frame (3, "TALB", { 1, 0xfe, 0xff, 0, 'B', 0, 'C' }),
                                                         frame (3, "TXXX", cat ({ 3 }, text ("MOOD"), { 0 }, text ("Calm"))),
                                                         frame (3, "COMM", cat ({ 0 }, text ("eng"), text ("iTunNORM"), { 0 }, text ("ignored"))),
                                                         frame (3, "COMM", cat ({ 0 }, text ("eng"), { 0 }, text ("Comment"))),
                                                         frame (3, "WXXX", cat ({ 0 }, text ("Shop"), { 0 }, text ("https://a.example"))),
                                                         frame (3, "WOAR", text ("https://b.example")),
                                                         frame (3, "TCON", cat ({ 0 }, text ("Jazz")), 0x80), // compressed
                                                         frame (3, "TYER", cat ({ 0 }, text ("1999"))))));

            expectEquals (metadata["TIT2"], String (CharPointer_UTF8 ("Caf\xc3\xa9")));
            expectEquals (metadata["TPE1"], String (CharPointer_UTF8 ("A\xf0\x9f\x98\x80")));
            expectEquals (metadata["TALB"], String ("BC"));
            expectEquals (metadata["MOOD"], String ("Calm"));
            expectEquals (metadata["COMM"], String ("Comment"));
            expectEquals (metadata["Shop"], String ("https://a.example"));
            expectEquals (metadata["WOAR"], String ("https://b.example"));
            expect (! metadata.containsKey ("TCON"));
            expectEquals (metadata["id3date"], String ("1999"));
        }

        beginTest ("ID3v2.3 whole-tag unsynchronisation is removed");
        {
            const auto metadata = parse (tag (3, 0x80, unsynchronise (frame (3, "TIT2", { 0, 'a', 0xff, 'b' }))));
            expectEquals (metadata["TIT2"], String (CharPointer_UTF8 ("a\xc3\xbf" "b")));
        }

        beginTest ("ID3v2.4 extended headers, frame flags, and multiple values");
        {
            const auto metadata = parse (tag (4, 0x40, cat ({ 0, 0, 0, 6, 1, 0 },
                                                            frame (4, "TIT2", { 2, 0, 'U', 0, 'T', 0, 'F' }),
                                                            frame (4, "TCON", cat ({ 3 }, text ("Rock"), { 0 }, text ("Jazz"))),
                                                            frame (4, "TPE1", cat ({ 0 }, text ("One"))),
                                                            frame (4, "TPE1", cat ({ 0 }, text ("Two"))),
                                                            frame (4, "TPE2", { 0, 0, 0, 4, 0, 'x', 0xff, 0, 'y' }, 0x03),
                                                            frame (4, "TDRC", cat ({ 3 }, text ("2024-05-01"))),
                                                            { 0, 0, 0, 0 }))); // padding

            expectEquals (metadata["TIT2"], String ("UTF"));
            expectEquals (metadata["TCON"], String ("Rock; Jazz"));
            expectEquals (metadata["TPE1"], String ("One; Two"));
            expectEquals (metadata["TPE2"], String (CharPointer_UTF8 ("x\xc3\xbfy")));
            expectEquals (metadata["id3genre"], String ("Rock; Jazz"));
            expectEquals (metadata["id3date"], String ("2024-05-01"));
        }

        beginTest ("An extended header flag without an extended header is tolerated");
        {
            const auto metadata = parse (tag (4, 0x40, frame (4, "TIT2", cat ({ 3 }, text ("Title")))));
            expectEquals (metadata["TIT2"], String ("Title"));
        }

        beginTest ("Ignored binary frames do not hide following text frames");
        {
            const auto metadata = parse (tag (4, 0, cat (frame (4, "APIC", Bytes (4096, 0xff), 0x02),
                                                         frame (4, "TIT2", { 3, 'E', 'n', 'd' }))));
            expectEquals (metadata.size(), 2);
            expectEquals (metadata["TIT2"], String ("End"));
        }

        beginTest ("Truncated and malformed ID3v2 tags are rejected safely");
        {
            const auto valid = tag (4, 0, cat (frame (4, "TIT2", cat ({ 1, 0xff, 0xfe }, { 'a', 0 })),
                                               frame (4, "COMM", cat ({ 0 }, text ("eng"), { 0 }, text ("c")))));

            for (size_t size = 0; size <= valid.size(); ++size)
            {
                StringPairArray metadata;
                detail::ID3::parseV2 (valid.data(), size, metadata);
            }

            auto oversized = valid;
            oversized[14] = 0x7f; // first frame size far exceeds the tag
            expectEquals (parse (oversized).size(), 0);

            auto badID = valid;
            badID[10] = 'x';
            expectEquals (parse (badID).size(), 0);
        }

        beginTest ("ID3v1 and ID3v1.1 tags are read");
        {
            auto v1 = v1Tag ("Title", "Artist", "Album", "1987", "A comment that fills thirty c", 0, 17);
            auto metadata = parseVersion1 (v1);
            expectEquals (metadata[ID3Tags::v1::comment], String ("A comment that fills thirty c"));
            expect (! metadata.containsKey (ID3Tags::v1::track));
            expectEquals (metadata[ID3Tags::v1::genre], String (17));

            auto v11 = v1Tag ("Title", "Artist", "Album", "1987", "Comment", 7, 255);
            metadata = parseVersion1 (v11);
            expectEquals (metadata["id3title"], String ("Title"));
            expectEquals (metadata["id3artist"], String ("Artist"));
            expectEquals (metadata["id3album"], String ("Album"));
            expectEquals (metadata["id3date"], String ("1987"));
            expectEquals (metadata["id3comment"], String ("Comment"));
            expectEquals (metadata["id3trackNumber"], String (7));
            expect (! metadata.containsKey (ID3Tags::v1::genre));
        }

        const std::unordered_map<String, String> written { { ID3Tags::v23::title,          String (CharPointer_UTF8 ("Title \xe2\x9c\x93")) },
                                                           { ID3Tags::v23::comment,        "Comment" },
                                                           { ID3Tags::v23::artistURL,      "https://a.example" },
                                                           { ID3Tags::v24::recordingTime,  "2024" },
                                                           { "id3artist",                  "Artist" },
                                                           { "id3title",                   "Ignored, since TIT2 is present" },
                                                           { "MOOD",                       "Calm" } };

        beginTest ("ID3v2.4 tags round trip");
        {
            const auto block = detail::ID3::createV24Tag (written, true);
            expect (block.has_value());

            if (! block.has_value())
                return;

            const auto metadata = parseBlock (*block);
            checkWrittenFrames (metadata);
            expectEquals (metadata["MOOD"], String ("Calm"));

            const auto empty = detail::ID3::createV24Tag ({ { "MOOD", "Calm" } }, false);
            expect (empty.has_value() && empty->isEmpty());
        }

        beginTest ("WAV id3 chunks round trip, leaving LIST INFO keys alone");
        {
            auto withInfo = written;
            withInfo[WavAudioFormat::riffInfoTrackNumber] = "3";

            WavAudioFormat format;
            const auto block = write (format, withInfo);
            const auto metadata = read (format, block);
            checkWrittenFrames (metadata);
            expect (! metadata.containsKey ("MOOD"));
            expectEquals (metadata[WavAudioFormat::riffInfoTrackNumber], String ("3"));
            expect (! metadata.containsKey ("id3trackNumber"));
        }

        beginTest ("Obsolete dates become v2.4 timestamps without changing LAME frame selection");
        {
            const std::unordered_map<String, String> dates { { "TYER", "2000" }, { "TDAT", "2902" },
                                                             { "TIME", "2359" }, { "TORY", "1987" },
                                                             { "id3date", "2000" } };
            const auto selected = detail::ID3::getFramesToWrite (dates, false);
            expect (std::find (selected.frames.begin(), selected.frames.end(),
                              std::make_pair (String ("TYER"), String ("2000"))) != selected.frames.end());

            const auto block = detail::ID3::createV24Tag (dates, false);
            expect (block.has_value());

            if (block.has_value())
            {
                const auto metadata = parseBlock (*block);
                expectEquals (metadata["TDRC"], String ("2000-02-29T23:59"));
                expectEquals (metadata["TDOR"], String ("1987"));
                expect (! metadata.containsKey ("TYER"));
                expect (! metadata.containsKey ("TDAT"));
                expect (! metadata.containsKey ("TIME"));
                expect (! metadata.containsKey ("TORY"));
            }

            auto explicitDates = dates;
            explicitDates["TDRC"] = "2024-06";
            explicitDates["TDOR"] = "1990";
            WavAudioFormat wavForDates;
            AiffAudioFormat aiffForDates;

            for (auto* format : { static_cast<AudioFormat*> (&wavForDates), static_cast<AudioFormat*> (&aiffForDates) })
            {
                const auto metadata = read (*format, write (*format, explicitDates));
                expectEquals (metadata["TDRC"], String ("2024-06"));
                expectEquals (metadata["TDOR"], String ("1990"));
            }

            const auto incomplete = detail::ID3::createV24Tag ({ { "TYER", "2001" }, { "TDAT", "2902" },
                                                                 { "TIME", "2359" }, { "TRDA", "Spring" } }, false);
            expect (incomplete.has_value());

            if (incomplete.has_value())
            {
                const auto metadata = parseBlock (*incomplete);
                expectEquals (metadata["TDRC"], String ("2001"));
                expectEquals (metadata["TDAT"], String ("2902"));
                expectEquals (metadata["TIME"], String ("2359"));
                expectEquals (metadata["TRDA"], String ("Spring"));
                const auto* bytes = static_cast<const uint8*> (incomplete->getData());
                expectEquals (String::fromUTF8 (reinterpret_cast<const char*> (bytes + 10), 4), String ("TDRC"));
                const auto nextFrame = 20 + detail::ID3::readSyncsafe (bytes + 14);
                expectEquals (String::fromUTF8 (reinterpret_cast<const char*> (bytes + nextFrame), 4), String ("TXXX"));
            }
        }

        beginTest ("The complete ID3 tag fits the reader limit, or writer creation fails without taking the stream");
        {
            const auto title = String::repeatedString ("x", (int) detail::ID3::maxTagSize - 21);
            const auto block = detail::ID3::createV24Tag ({ { "TIT2", title } }, false);
            expect (block.has_value());

            if (block.has_value())
                expectEquals (block->getSize(), detail::ID3::maxTagSize);

            expect (! detail::ID3::createV24Tag ({ { "TIT2", title + "x" } }, false).has_value());
            expect (! detail::ID3::createV24Tag ({ { "TIT2", title }, { "TCOM", "x" } }, false).has_value());
            expect (! detail::ID3::createV24Tag ({ { "CUSTOM", title } }, true).has_value());

            WavAudioFormat wav;
            AiffAudioFormat aiff;

            for (auto* format : { static_cast<AudioFormat*> (&wav), static_cast<AudioFormat*> (&aiff) })
            {
                const auto metadata = read (*format, write (*format, { { "TIT2", title } }));
                expectEquals (metadata["TIT2"].length(), title.length());

                MemoryBlock output;
                std::unique_ptr<OutputStream> out = std::make_unique<MemoryOutputStream> (output, false);
                const auto* original = out.get();
                auto writer = format->createWriterFor (out, AudioFormatWriterOptions{}.withSampleRate (44100)
                                                                                    .withNumChannels (1)
                                                                                    .withBitsPerSample (16)
                                                                                    .withMetadataValues ({ { "TIT2", title + "x" } }));
                expect (writer == nullptr);
                expect (out.get() == original);
                expectEquals (out->getPosition(), (int64) 0);
            }
        }

        beginTest ("AIFF ID3 chunks round trip");
        {
            AiffAudioFormat format;
            const auto metadata = read (format, write (format, written));
            checkWrittenFrames (metadata);
            expect (! metadata.containsKey ("MOOD"));

           #if JUCE_MAC || JUCE_IOS
            beginTest ("CoreAudio reads the AIFF info dictionary");
            CoreAudioFormat coreAudio (CoreAudioFormat::StreamKind::kAiff);
            const auto info = read (coreAudio, write (format, written));
            expectEquals (info["title"], written.at (ID3Tags::v23::title));
            expectEquals (info["artist"], String ("Artist"));
           #endif
        }

       #if JUCE_USE_MP3AUDIOFORMAT
        beginTest ("MP3 ID3v2 and ID3v1 tags are read");
        {
            const auto v2 = detail::ID3::createV24Tag (written, true);
            expect (v2.has_value());

            if (! v2.has_value())
                return;

            MemoryOutputStream stream;
            stream << *v2;

            for (int i = 0; i < 20; ++i)
            {
                const uint8 silentFrame[417] { 0xff, 0xfb, 0x90, 0x00 }; // MPEG-1 layer III, 128 kbps, 44.1 kHz
                stream.write (silentFrame, sizeof (silentFrame));
            }

            const auto v1 = v1Tag ("V1 title", "", "", "", "", 4, 255);
            stream.write (v1.data(), v1.size());

            MP3AudioFormat format;
            const auto metadata = read (format, stream.getMemoryBlock());
            checkWrittenFrames (metadata);
            expectEquals (metadata["MOOD"], String ("Calm"));
            expectEquals (metadata[ID3Tags::v1::title], String ("V1 title"));
            expectEquals (metadata["id3trackNumber"], String (4));
        }
       #endif
    }

private:
    using Bytes = std::vector<uint8>;

    static StringPairArray parseBlock (const MemoryBlock& block)
    {
        return parse ({ static_cast<const uint8*> (block.getData()), static_cast<const uint8*> (block.getData()) + block.getSize() });
    }

    static Bytes cat (const Bytes& a,      const Bytes& b,      const Bytes& c = {}, const Bytes& d = {}, const Bytes& e = {},
                      const Bytes& f = {}, const Bytes& g = {}, const Bytes& h = {}, const Bytes& i = {}, const Bytes& j = {})
    {
        Bytes result;

        for (const auto* part : { &a, &b, &c, &d, &e, &f, &g, &h, &i, &j })
            result.insert (result.end(), part->begin(), part->end());

        return result;
    }

    static Bytes text (const char* s)
    {
        return { reinterpret_cast<const uint8*> (s), reinterpret_cast<const uint8*> (s) + std::strlen (s) };
    }

    static Bytes syncsafe (size_t n)
    {
        return { (uint8) ((n >> 21) & 0x7f), (uint8) ((n >> 14) & 0x7f), (uint8) ((n >> 7) & 0x7f), (uint8) (n & 0x7f) };
    }

    static Bytes frame (int version, const char* id, const Bytes& payload, uint8 flags = 0)
    {
        const auto n = payload.size();

        if (version == 2)
            return cat (text (id), { (uint8) (n >> 16), (uint8) (n >> 8), (uint8) n }, payload);

        const auto size = version == 3 ? Bytes { (uint8) (n >> 24), (uint8) (n >> 16), (uint8) (n >> 8), (uint8) n }
                                       : syncsafe (n);
        return cat (text (id), size, { 0, flags }, payload);
    }

    static Bytes tag (int version, uint8 flags, const Bytes& body)
    {
        return cat (text ("ID3"), { (uint8) version, 0, flags }, syncsafe (body.size()), body);
    }

    static Bytes unsynchronise (const Bytes& data)
    {
        Bytes result;

        for (const auto b : data)
        {
            result.push_back (b);

            if (b == 0xff)
                result.push_back (0);
        }

        return result;
    }

    static Bytes v1Tag (const char* title, const char* artist, const char* album, const char* year,
                        const char* comment, uint8 track, uint8 genre)
    {
        Bytes result (128, 0);
        const auto put = [&] (size_t offset, const char* s) { std::memcpy (result.data() + offset, s, std::strlen (s)); };
        put (0, "TAG");
        put (3, title);
        put (33, artist);
        put (63, album);
        put (93, year);
        put (97, comment);
        result[126] = track;
        result[127] = genre;
        return result;
    }

    static StringPairArray parse (const Bytes& data)
    {
        StringPairArray metadata;
        detail::ID3::parseV2 (data.data(), data.size(), metadata);
        detail::ID3::addLegacyAliases (metadata);
        return metadata;
    }

    static StringPairArray parseVersion1 (const Bytes& data)
    {
        StringPairArray metadata;
        detail::ID3::parseV1 (data.data(), data.size(), metadata);
        detail::ID3::addLegacyAliases (metadata);
        return metadata;
    }

    void checkWrittenFrames (const StringPairArray& metadata)
    {
        expectEquals (metadata[ID3Tags::v23::title], String (CharPointer_UTF8 ("Title \xe2\x9c\x93")));
        expectEquals (metadata[ID3Tags::v23::artist], String ("Artist"));
        expectEquals (metadata[ID3Tags::v23::comment], String ("Comment"));
        expectEquals (metadata[ID3Tags::v23::artistURL], String ("https://a.example"));
        expectEquals (metadata["id3title"], metadata[ID3Tags::v23::title]);
        expectEquals (metadata["id3date"], String ("2024"));
    }

    MemoryBlock write (AudioFormat& format, const std::unordered_map<String, String>& metadata)
    {
        MemoryBlock block;
        std::unique_ptr<OutputStream> out = std::make_unique<MemoryOutputStream> (block, false);

        if (auto writer = format.createWriterFor (out, AudioFormatWriterOptions{}.withSampleRate (44100.0)
                                                                                .withNumChannels (1)
                                                                                .withBitsPerSample (16)
                                                                                .withMetadataValues (metadata)))
        {
            AudioBuffer<float> silence (1, 101);
            silence.clear();
            expect (writer->writeFromAudioSampleBuffer (silence, 0, silence.getNumSamples()));
        }
        else
        {
            expect (false, "Couldn't create a writer");
        }

        return block;
    }

    StringPairArray read (AudioFormat& format, const MemoryBlock& block)
    {
        std::unique_ptr<AudioFormatReader> reader (format.createReaderFor (new MemoryInputStream (block, true), true));
        expect (reader != nullptr);
        return reader != nullptr ? reader->metadataValues : StringPairArray();
    }
};

static ID3TagsTests id3TagsTests;

} // namespace juce

#endif
