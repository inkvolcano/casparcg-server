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
 */

#include "../StdAfx.h"

#include "item_transform.h"

#include "../frame/draw_frame.h"

#include <utility>

namespace caspar { namespace core {

item_transform::item_transform(tweened_transform tween, bool started)
    : tween_(std::move(tween))
    , started_(started)
{
}

void item_transform::tick()
{
    if (started_)
        tween_.tick(1);
}

void item_transform::start() { started_ = true; }

frame_transform item_transform::fetch_for_frame(bool playing)
{
    if (playing && !started_) {
        // The same as for a layer, where the first frame that is drawn is already one step into the animation
        start();
        tick();
    }
    return tween_.fetch();
}

class placed_producer : public frame_producer
{
    const spl::shared_ptr<frame_producer> producer_;
    const spl::shared_ptr<item_transform> transform_;

  public:
    placed_producer(spl::shared_ptr<frame_producer> producer, spl::shared_ptr<item_transform> transform)
        : producer_(std::move(producer))
        , transform_(std::move(transform))
    {
    }

    const spl::shared_ptr<frame_producer>& producer() const { return producer_; }

    draw_frame place(draw_frame frame, bool playing) const
    {
        return frame ? draw_frame::place(std::move(frame), transform_->fetch_for_frame(playing)) : frame;
    }

    // frame_producer

    draw_frame receive_impl(const video_field field, int nb_samples) override
    {
        return place(producer_->receive(field, nb_samples), true);
    }
    draw_frame last_frame(const video_field field) override { return place(producer_->last_frame(field), false); }
    // This is for looking at the item before it is on air, so does not have the transform
    draw_frame first_frame(const video_field field) override { return producer_->first_frame(field); }

    std::future<std::wstring> call(const std::vector<std::wstring>& params) override { return producer_->call(params); }
    monitor::state            state() const override { return producer_->state(); }
    std::wstring              print() const override { return producer_->print(); }
    std::wstring              name() const override { return producer_->name(); }
    uint32_t                  frame_number() const override { return producer_->frame_number(); }
    uint32_t                  nb_frames() const override { return producer_->nb_frames(); }
    std::optional<int64_t>    auto_play_delta() const override { return producer_->auto_play_delta(); }
    bool                      is_ready() override { return producer_->is_ready(); }

    void leading_producer(const spl::shared_ptr<frame_producer>& producer) override
    {
        producer_->leading_producer(producer);
    }
    spl::shared_ptr<frame_producer> following_producer() const override
    {
        auto following = producer_->following_producer();
        if (following == frame_producer::empty())
            return following;
        return spl::make_shared<placed_producer>(following, transform_);
    }
};

spl::shared_ptr<frame_producer> create_placed_producer(const spl::shared_ptr<frame_producer>& producer,
                                                       const spl::shared_ptr<item_transform>& transform,
                                                       bool                                   whole)
{
    if (producer == frame_producer::empty())
        return producer;

    auto wrap = [&](const spl::shared_ptr<frame_producer>& destination) -> spl::shared_ptr<frame_producer> {
        if (destination == frame_producer::empty())
            return destination;
        return spl::make_shared<placed_producer>(destination, transform);
    };

    if (!whole && producer->wrap_destination(wrap))
        return producer;

    return wrap(producer);
}

spl::shared_ptr<frame_producer> unwrap_placed_producer(const spl::shared_ptr<frame_producer>& producer)
{
    auto placed = dynamic_cast<const placed_producer*>(producer.get());
    return placed ? placed->producer() : producer;
}

}} // namespace caspar::core
