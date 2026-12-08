// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

const BIOME_COUNT = 5; // hell_creek, garden, ocean, desert, halloween

class GameClient
{
    constructor(user, server, nonce, name)
    {
        this.user = user;
        this.server = server;
        this.nonce = nonce;
        this.name = name;
        this.needs_gameserver_update = false;
        this.needs_database_update = false;
    }

    write(encoder)
    {
        const user = this.user;
        encoder.WriteVarUint(this.nonce);
        encoder.WriteStringNT(user.uuid);
        encoder.WriteStringNT(user.token);
        encoder.WriteStringNT(this.name);
        encoder.WriteStringNT(user.discord_id);
        encoder.WriteFloat64(user.xp);
        encoder.WriteUint8(user.checkpoint);
        for (let b = 0; b < BIOME_COUNT; ++b)
            encoder.WriteVarUint((user.record_wave && user.record_wave[b]) || 0);
        for (const petal of Object.keys(user.petals))
        {
            if (!(user.petals[petal] > 0))
                continue;
            const [id, rarity] = petal.split(":");
            encoder.WriteUint8(id);
            encoder.WriteUint8(rarity);
            encoder.WriteVarUint(user.petals[petal]);
        }
        encoder.WriteUint8(0);
        for (const petal of Object.keys(user.failed_crafts))
        {
            if (!(user.failed_crafts[petal] > 0))
                continue;
            const [id, rarity] = petal.split(":");
            encoder.WriteUint8(id);
            encoder.WriteUint8(rarity);
            encoder.WriteVarUint(user.failed_crafts[petal]);
        }
        encoder.WriteUint8(0);
        for (const mob of Object.keys(user.mob_gallery))
        {
            if (!(user.mob_gallery[mob] > 0))
                continue;
            const [id, rarity] = mob.split(":");
            encoder.WriteUint8(+id + 1);
            encoder.WriteUint8(rarity);
            encoder.WriteVarUint(user.mob_gallery[mob]);
        }
        encoder.WriteUint8(0);
        encoder.WriteUint8(user.code_redeemed || 0);
        encoder.WriteVarUint(user.play_seconds || 0);
        encoder.WriteVarUint(user.created_at || 0);
        const nowSec = Math.floor(Date.now() / 1000);
        if (user.daily_last_claim > 0 && (nowSec - user.daily_last_claim) > 172800)
        {
            user.daily_streak = 0;
        }
        encoder.WriteVarUint(user.daily_streak || 0);
        encoder.WriteVarUint(user.max_daily_streak || user.daily_streak || 0);
        encoder.WriteVarUint(user.daily_stars || 0);
        encoder.WriteVarUint(user.daily_last_claim || 0);
        encoder.WriteUint8(user.drop_buff_mult || 1);
        encoder.WriteVarUint(user.drop_buff_expire || 0);
        this.needs_gameserver_update = false;
    }
}

module.exports = GameClient;
