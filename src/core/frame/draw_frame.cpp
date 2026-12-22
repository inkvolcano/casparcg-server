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
#include "draw_frame.h"

#include "frame.h"
#include "frame_transform.h"
#include "frame_visitor.h"

#include <boost/variant.hpp>

#include <algorithm>
#include <vector>

namespace caspar { namespace core {

using frame_t = boost::variant<boost::blank, const_frame, std::vector<draw_frame>>;

struct draw_frame::impl
{
    frame_t         frame_;
    frame_transform transform_;
    bool            placed_ = false;

  public:
    impl() {}

    impl(frame_t frame)
        : frame_(std::move(frame))
    {
    }

    void accept(frame_visitor& visitor) const
    {
        struct accept_visitor : public boost::static_visitor<void>
        {
            frame_visitor& visitor;

            accept_visitor(frame_visitor& visitor)
                : visitor(visitor)
            {
            }

            void operator()(boost::blank /*unused*/) const {}

            void operator()(const const_frame& frame) const { visitor.visit(frame); }

            void operator()(const std::vector<draw_frame>& frames) const
            {
                for (auto& frame : frames) {
                    frame.accept(visitor);
                }
            }
        };
        visitor.push(transform_);
        boost::apply_visitor(accept_visitor{visitor}, frame_);
        visitor.pop();
    }

    std::vector<draw_frame>* children() { return boost::get<std::vector<draw_frame>>(&frame_); }

    bool has_placed()
    {
        if (placed_)
            return true;

        auto frames = children();
        return frames && std::any_of(frames->begin(), frames->end(), [](auto& frame) { return frame.has_placed(); });
    }

    /**
     * Collect the placed frames of a group, with the transforms of the group applied inside the transform of each.
     * Transforms are ordered from the outermost to the innermost.
     */
    static void collect_placed(draw_frame frame, std::vector<frame_transform> inside, std::vector<draw_frame>& result)
    {
        if (frame.impl_->placed_) {
            auto content = draw_frame(std::move(*frame.impl_->children()));
            for (auto it = inside.rbegin(); it != inside.rend(); ++it)
                content = draw_frame::push(std::move(content), *it);

            result.push_back(draw_frame::push(std::move(content), frame.impl_->transform_));
        } else if (frame.has_placed()) {
            inside.push_back(frame.impl_->transform_);
            for (auto& child : *frame.impl_->children())
                collect_placed(std::move(child), inside, result);
        } else if (frame) {
            for (auto it = inside.rbegin(); it != inside.rend(); ++it)
                frame = draw_frame::push(std::move(frame), *it);

            result.push_back(std::move(frame));
        }
    }

    static const draw_frame* last_placed(const draw_frame& frame)
    {
        if (!frame.has_placed())
            return nullptr;
        if (frame.impl_->placed_)
            return &frame;

        auto& frames = *frame.impl_->children();
        for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
            if (auto placed = last_placed(*it))
                return placed;
        }
        return nullptr;
    }

    bool operator==(const impl& other) const { return frame_ == other.frame_ && transform_ == other.transform_; }
};

draw_frame::draw_frame()
    : impl_(new impl())
{
}
draw_frame::draw_frame(const draw_frame& other)
    : impl_(new impl())
{
    impl_->frame_     = other.impl_->frame_;
    impl_->transform_ = other.impl_->transform_;
    impl_->placed_    = other.impl_->placed_;
}

draw_frame::draw_frame(draw_frame&& other)
    : impl_(std::move(other.impl_))
{
}
draw_frame::draw_frame(const_frame frame)
    : impl_(new impl(std::move(frame)))
{
}
draw_frame::draw_frame(mutable_frame&& frame)
    : impl_(new impl(std::move(frame)))
{
}
draw_frame::draw_frame(std::vector<draw_frame> frames)
    : impl_(new impl(std::move(frames)))
{
}
draw_frame::~draw_frame() {}
draw_frame& draw_frame::operator=(draw_frame other)
{
    impl_ = std::move(other.impl_);
    return *this;
}
void                   draw_frame::swap(draw_frame& other) { impl_.swap(other.impl_); }
const frame_transform& draw_frame::transform() const { return impl_->transform_; }
frame_transform&       draw_frame::transform() { return impl_->transform_; }
void                   draw_frame::accept(frame_visitor& visitor) const { impl_->accept(visitor); }
bool                   draw_frame::operator==(const draw_frame& other) const { return impl_ && *impl_ == *other.impl_; }
bool                   draw_frame::operator!=(const draw_frame& other) const { return !(*this == other); }

draw_frame draw_frame::over(draw_frame frame1, draw_frame frame2)
{
    if (!frame1 && !frame2) {
        return draw_frame{};
    }

    std::vector<draw_frame> frames;
    frames.push_back(std::move(frame1));
    frames.push_back(std::move(frame2));
    return draw_frame(std::move(frames));
}

draw_frame draw_frame::mask(draw_frame fill, draw_frame key)
{
    if (!fill || !key) {
        return draw_frame{};
    }

    std::vector<draw_frame> frames;
    key.transform().image_transform.is_key = true;
    frames.push_back(std::move(key));
    frames.push_back(std::move(fill));
    return draw_frame(std::move(frames));
}

draw_frame draw_frame::push(draw_frame frame)
{
    std::vector<draw_frame> frames;
    frames.push_back(std::move(frame));
    return draw_frame(std::move(frames));
}

draw_frame draw_frame::push(draw_frame frame, const frame_transform& transform)
{
    std::vector<draw_frame> frames;
    frames.push_back(std::move(frame));
    auto result        = draw_frame(std::move(frames));
    result.transform() = std::move(transform);
    return result;
}

draw_frame draw_frame::pop(const draw_frame& frame)
{
    draw_frame result;
    result.impl_->frame_ = frame.impl_->frame_;
    return result;
}

draw_frame draw_frame::still(draw_frame frame)
{
    frame.transform().audio_transform.volume = 0.0;
    frame.transform().audio_transform.immediate_volume = true;
    return frame;
}

draw_frame draw_frame::place(draw_frame content, const frame_transform& transform)
{
    auto result = push(std::move(content), transform);

    result.transform().image_transform.enable_geometry_modifiers = true;
    result.impl_->placed_                                        = true;
    return result;
}

draw_frame draw_frame::place_like(draw_frame content, const draw_frame& other)
{
    auto placed = impl::last_placed(other);
    if (!placed)
        return content;

    const auto& source = placed->transform().image_transform;

    frame_transform transform;
    transform.image_transform.anchor           = source.anchor;
    transform.image_transform.fill_translation = source.fill_translation;
    transform.image_transform.fill_scale       = source.fill_scale;
    transform.image_transform.clip_translation = source.clip_translation;
    transform.image_transform.clip_scale       = source.clip_scale;
    transform.image_transform.angle            = source.angle;
    transform.image_transform.crop             = source.crop;
    transform.image_transform.perspective      = source.perspective;
    // This does not change how the content is drawn, but keeps it together with the other frame in flatten_placed
    transform.image_transform.blend_mode = source.blend_mode;
    return place(std::move(content), transform);
}

draw_frame draw_frame::flatten_placed(draw_frame frame)
{
    std::vector<draw_frame> items;
    impl::collect_placed(std::move(frame), {}, items);

    // An item which is a key is for the layer above. When drawn first, it would instead cut a hole for the other item
    std::stable_partition(
        items.begin(), items.end(), [](auto& item) { return !item.transform().image_transform.is_key; });

    auto blend_mode = [](const draw_frame& item) { return item.transform().image_transform.blend_mode; };

    if (items.empty())
        return draw_frame{};

    // The blend mode applies to a layer as a whole. If it is the same for all items, then this can be a single layer
    if (std::all_of(items.begin(), items.end(), [&](auto& item) { return blend_mode(item) == blend_mode(items[0]); })) {
        auto mode   = blend_mode(items[0]);
        auto result = draw_frame(std::move(items));

        result.transform().image_transform.blend_mode = mode;
        return result;
    }

    // Otherwise, each needs to be a layer of its own
    std::vector<draw_frame> layers;
    for (auto it = items.begin(); it != items.end();) {
        auto mode  = blend_mode(*it);
        auto end   = std::find_if(it, items.end(), [&](auto& item) { return blend_mode(item) != mode; });
        auto layer = draw_frame(std::vector<draw_frame>(it, end));

        layer.transform().image_transform.blend_mode  = mode;
        layer.transform().image_transform.layer_depth = 1;
        layers.push_back(std::move(layer));
        it = end;
    }
    return draw_frame(std::move(layers));
}

bool draw_frame::has_placed() const { return impl_ && impl_->has_placed(); }

draw_frame draw_frame::empty() { return draw_frame(std::vector<draw_frame>{}); }

draw_frame::operator bool() const { return impl_ && impl_->frame_.which() != 0; }

}} // namespace caspar::core
