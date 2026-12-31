<img src="frontend-v2/public/logo.svg" align="right" height="75px"></a>
# Clef

Clef is a self-hosted music metadata editor that you run with Docker and access from your browser. It supports tag normalization, multi-valued tag, and change history with undo.

# Features

- Multi-valued editing
- Change history
- Remote file upload
- Easy setup
- Browser-based

# Run with Docker

Choose one of the methods below. Docker downloads the [Clef image](https://hub.docker.com/r/myooker/clef) automatically.

## Docker Compose

Save this as `docker-compose.yaml`:

```yaml
services:
  clef:
    image: myooker/clef:1.0.0
    restart: unless-stopped
    ports:
      - "127.0.0.1:8080:80"
    volumes:
      - "/path/to/music:/music"
      - clef-data:/data

volumes:
  clef-data:
```

From the directory containing `docker-compose.yaml`, run:

```bash
docker compose up -d
docker compose logs -f clef
```

## Docker CLI

```bash
docker run -d \
  --name clef \
  --restart unless-stopped \
  -p 127.0.0.1:8080:80 \
  -v "/path/to/music:/music" \
  -v clef-data:/data \
  myooker/clef:1.0.0

docker logs -f clef
```

## First login

On first startup, Clef prints the generated password for the `clef` administrator account in the logs.

Open [http://localhost:8080](http://localhost:8080) on the Docker host and sign in.

# About AI usage

The frontend was built entirely with AI. At the moment, I’m not interested in learning frontend web technologies, so I rely on AI to handle that part.

Please treat the frontend as a simple demo interface - the main focus of this project is the backend and its functionality.

# Screenshots

![overview](screenshots/screenshot-1.png)
![screenshot-02](screenshots/screenshot-2.png)
![history-overview](screenshots/screenshot-3.png)
