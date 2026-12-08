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

//==============================================================================
/**
    The standard Vorbis comment field names, used by FLAC, Ogg Vorbis, and Opus.

    Readers of these formats store every field in AudioFormatReader::metadataValues
    using the field name found in the file. Field names are case-insensitive. When a
    field occurs more than once, its values are joined with "; ".

    Writers of these formats accept these keys, any other valid field name (printable
    ASCII from 0x20 to 0x7D, excluding '='), and the legacy keys such as
    OggVorbisAudioFormat::id3title.

    @see https://xiph.org/vorbis/doc/v-comment.html, FlacAudioFormat,
         OggVorbisAudioFormat, OpusAudioFormat

    @tags{Audio}
*/
namespace VorbisComment
{
    inline constexpr const char* title          = "TITLE";          /**< The track or work name. */
    inline constexpr const char* version        = "VERSION";        /**< Distinguishes multiple versions of the same work. */
    inline constexpr const char* album          = "ALBUM";          /**< The collection name to which this track belongs. */
    inline constexpr const char* trackNumber    = "TRACKNUMBER";    /**< The track number of this piece within its collection. */
    inline constexpr const char* artist         = "ARTIST";         /**< The artist generally considered responsible for the work. */
    inline constexpr const char* performer      = "PERFORMER";      /**< The artist(s) who performed the work. */
    inline constexpr const char* copyright      = "COPYRIGHT";      /**< Copyright attribution. */
    inline constexpr const char* license        = "LICENSE";        /**< Licence information. */
    inline constexpr const char* organisation   = "ORGANIZATION";   /**< The organisation producing the track, such as a record label. */
    inline constexpr const char* description    = "DESCRIPTION";    /**< A short text description of the contents. */
    inline constexpr const char* genre          = "GENRE";          /**< A short text indication of the music genre. */
    inline constexpr const char* date           = "DATE";           /**< The date the track was recorded. */
    inline constexpr const char* location       = "LOCATION";       /**< The location where the track was recorded. */
    inline constexpr const char* contact        = "CONTACT";        /**< Contact information for the creators or distributors. */
    inline constexpr const char* isrc           = "ISRC";           /**< The International Standard Recording Code. */

    /** The software used to encode the stream.

        This is not part of the specification but is widely written by encoders,
        including libFLAC and libvorbis tools.
    */
    inline constexpr const char* encoder        = "ENCODER";

    /** Returns every field name declared in this namespace. */
    JUCE_API const StringArray& getAll();

    /** Returns true if the given name is one of the fields declared in this namespace,
        ignoring case.
    */
    JUCE_API bool isVorbisComment (StringRef name);
}

} // namespace juce
