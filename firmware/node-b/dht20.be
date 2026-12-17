class GreenhouseDHT20
    var temperature
    var humidity

    def init()
        self.temperature = nil
        self.humidity = nil
    end

    def every_second()
        if !wire1.enabled()
            self.temperature = nil
            self.humidity = nil
            return nil
        end

        # Trigger a measurement, then read it asynchronously.
        wire1.write_bytes(0x38, 0xAC, bytes("3300"))
        tasmota.set_timer(120, /-> self.read_measurement())
    end

    def read_measurement()
        var data = []
        wire1._request_from(0x38, 7)
        while wire1._available() && size(data) < 7
            data.push(wire1._read())
        end

        self.temperature = nil
        self.humidity = nil

        # Reject incomplete, busy or uncalibrated measurements.
        if size(data) != 7
            return nil
        end
        if (data[0] & 0x98) != 0x18
            return nil
        end

        # DHT20 CRC-8: initial value 0xFF, polynomial 0x31.
        var checksum = 0xFF
        for i:0..5
            checksum = checksum ^ data[i]
            for bit:0..7
                if (checksum & 0x80) != 0
                    checksum = ((checksum << 1) ^ 0x31) & 0xFF
                else
                    checksum = (checksum << 1) & 0xFF
                end
            end
        end
        if checksum != data[6]
            return nil
        end

        var raw_humidity = (data[1] << 12) | (data[2] << 4) | (data[3] >> 4)
        var raw_temperature = ((data[3] & 0x0F) << 16) | (data[4] << 8) | data[5]

        self.humidity = raw_humidity * 100.0 / 1048576.0
        self.temperature = raw_temperature * 200.0 / 1048576.0 - 50.0
    end

    def web_sensor()
        if self.temperature == nil return nil end
        import string
        tasmota.web_send_decimal(string.format(
            "{s}DHT20 Temperature{m}%.1f &deg;C{e}", self.temperature))
        tasmota.web_send_decimal(string.format(
            "{s}DHT20 Humidity{m}%.1f %%{e}", self.humidity))
    end

    def json_append()
        if self.temperature == nil return nil end
        import string
        tasmota.response_append(string.format(
            ',"DHT20":{"Temperature":%.2f,"Humidity":%.2f}',
            self.temperature, self.humidity))
    end
end

tasmota.add_driver(GreenhouseDHT20())
print("DHT20 Berry driver registered")
