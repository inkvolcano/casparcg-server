/*
 * Copyright (c) 2011 Sveriges Television AB <info@casparcg.com>
 *
 * This file is part of CasparCG (www.casparcg.com).
 *
 * CasparCG is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * CasparCG is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with CasparCG. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Robert Nagy, ronag89@gmail.com
 */
#pragma once

#include <memory>
#include <vector>

namespace caspar { namespace core {

class draw_frame final
{
  public:
    static draw_frame over(draw_frame frame1, draw_frame frame2);
    static draw_frame mask(draw_frame fill, draw_frame key);
    static draw_frame still(draw_frame frame);
    static draw_frame push(draw_frame frame);
    static draw_frame push(draw_frame frame, const struct frame_transform& transform);
    static draw_frame pop(const draw_frame& frame);
    static draw_frame empty();

    /**
     * Wrap a frame in the transform that belongs to the item it came from. The result is marked as "placed", which lets
     * the frame of a transition between two items apply its movement and fading inside the transform of each item.
     */
    static draw_frame place(draw_frame content, const struct frame_transform& transform);

    /**
     * Put a frame (such as the mask of a sting) in the same position as an already placed frame. Only the geometry is
     * used. The content is returned unchanged when the other frame is not placed.
     */
    static draw_frame place_like(draw_frame content, const draw_frame& other);

    /**
     * Turn a frame that is or holds placed frames into a normal frame, which can be used as the frame of a layer.
     */
    static draw_frame flatten_placed(draw_frame frame);

    /**
     * Whether this is a placed frame, or a group (such as a transition between two items) that holds placed frames.
     */
    bool has_placed() const;

    draw_frame();
    draw_frame(const draw_frame& other);
    draw_frame(draw_frame&& other) noexcept;
    draw_frame(class const_frame frame);
    draw_frame(class mutable_frame&& frame);
    draw_frame(std::vector<draw_frame> frames);

    ~draw_frame();

    draw_frame& operator=(draw_frame other);

    void swap(draw_frame& other);

    void accept(class frame_visitor& visitor) const;

    bool operator==(const draw_frame& other) const;
    bool operator!=(const draw_frame& other) const;

    const struct frame_transform& transform() const;
    struct frame_transform&       transform();

    explicit operator bool() const;

  private:
    struct impl;
    std::unique_ptr<impl> impl_;
};

}} // namespace caspar::core
