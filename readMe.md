##### 🚀 Quick Start (No Auth - Testing Only)

```bash
docker run -d --name mosquitto --restart unless-stopped -p 1883:1883 eclipse-mosquitto:latest mosquitto -c /mosquitto-no-auth.conf
```

**Note:** If you get a config file error, remove the container and use Step 2 & 3 below instead:
```bash
docker rm -f mosquitto
```

##### Step 2: Create Config File

Create `C:\mosquitto\config\mosquitto.conf`:

```conf
listener 1883
allow_anonymous true
persistence true
persistence_location /mosquitto/data/
log_dest stdout
```

##### Step 3: Run with Config

```bash
docker run -d ^
  --name mosquitto ^
  --restart unless-stopped ^
  -p 1883:1883 ^
  -v C:\mosquitto\config:/mosquitto/config ^
  -v C:\mosquitto\data:/mosquitto/data ^
  eclipse-mosquitto:latest
```

**Alternative single-line command:**
```bash
docker run -d --name mosquitto --restart unless-stopped -p 1883:1883 -v C:\mosquitto\config:/mosquitto/config -v C:\mosquitto\data:/mosquitto/data eclipse-mosquitto:latest
```

##### 🎮 Essential Commands

```bash
# Start
docker start mosquitto

# Stop
docker stop mosquitto

# View logs
docker logs -f mosquitto

# Monitor messages
docker exec -it mosquitto mosquitto_sub -t "sensor/#" -v

# Test publish
docker exec -it mosquitto mosquitto_pub -t "test" -m "Hello"

# Remove (to start fresh)
docker rm -f mosquitto