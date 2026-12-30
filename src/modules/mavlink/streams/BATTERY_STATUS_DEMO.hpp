/****************************************************************************
 *
 *   Copyright (c) 2020 PX4 Development Team. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 * 3. Neither the name PX4 nor the names of its contributors may be
 *    used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/
#include <uORB/topics/battery_status.h>

class MavlinkStreamBatteryStatusDemo : public MavlinkStream
{
public:
    static MavlinkStream *new_instance(Mavlink *mavlink)
    {
	return new MavlinkStreamBatteryStatusDemo(mavlink);
    }
    const char *get_name() const
    {
	return MavlinkStreamBatteryStatusDemo::get_name_static();
    }
    static const char *get_name_static()
    {
	return "BATTERY_STATUS_DEMO";
    }
    static uint16_t get_id_static()
    {
	return MAVLINK_MSG_ID_BATTERY_STATUS_DEMO;
    }
    uint16_t get_id()
    {
	return get_id_static();
    }
    unsigned get_size()
    {
	return MAVLINK_MSG_ID_BATTERY_STATUS_DEMO_LEN + MAVLINK_NUM_NON_PAYLOAD_BYTES;
    }

private:
    //Subscription to array of uORB battery status instances
    uORB::SubscriptionMultiArray<battery_status_s, battery_status_s::MAX_INSTANCES> _battery_status_sub{ORB_ID::battery_status};
    // SubscriptionMultiArray subscription is needed because battery has multiple instances.
    // uORB::Subscription is used to subscribe to a single-instance topic.

    /* do not allow top copying this class*/
    MavlinkStreamBatteryStatusDemo(MavlinkStreamBatteryStatusDemo &);
    MavlinkStreamBatteryStatusDemo& operator = (const MavlinkStreamBatteryStatusDemo &);

protected:
    explicit MavlinkStreamBatteryStatusDemo(Mavlink *mavlink) : MavlinkStream(mavlink)
    {}

    bool send() override
    {
	bool updated = false;

	// Loop through _battery_status_sub (subscription to array of BatteryStatus instances)
	for (auto &battery_sub : _battery_status_sub) {
	    // battery_status_sub is a struct that can hold the battery object topic
	    battery_status_s battery_status;

	    // Update battery_status and publich only if the status has changed
	    if (battery_sub.update(&battery_status)) {
		// mavlink_battery_status_demo_t is the MAVLink message object
		mavlink_battery_status_demo_t bat_msg{};

		bat_msg.id = battery_status.id - 1;
		bat_msg.percent_remaining = (battery_status.connected) ? roundf(battery_status.remaining * 100.0f) : -1;

		// check if temperature is valid
		if (battery_status.connected && PX4_ISFINITE(battery_status.temperature)) {
		    bat_msg.temperature = battery_status.temperature * 100.0f;
		} else {
		    bat_msg.temperature = INT16_MAX;
		}

		// Send the message
		mavlink_msg_battery_status_demo_send_struct(_mavlink->get_channel(), &bat_msg);
		updated = true;
	    }
	}

	return updated;
    }
};
