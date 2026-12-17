# VibeNest — Full-Stack Social Media Web Application

**VibeNest** is a full-stack social networking web application engineered with a multithreaded **C++ (CrowCpp)** backend, a relational **MySQL 8.0** database, and a responsive **HTML / Tailwind CSS / JavaScript** frontend. Built in a containerized Linux development environment and deployed on AWS EC2, VibeNest supports user authentication, social feeds, media uploads, friend networks, and direct messaging.

### Key Features
* **User Authentication & Profiles:** Secure account registration, login sessions, and customizable user profiles with profile picture uploads and color themes.
* **Social Feed & Engagement:** Create text and multimedia posts (`PNG`, `JPEG`, `MP4`), interact via post likes and comments, and like individual comments.
* **Friendships & Direct Messaging:** Send, accept, or block friend requests using a normalized relational graph (`friendships`), and exchange direct text and media messages with read-status tracking and soft deletion.
* **Modular C++ REST Architecture:** Organized into distinct Crow Blueprints (`AuthRoutes`, `ProfileRoutes`, `PostRoutes`, `CommentRoutes`, `MediaRoutes`, `FriendshipRoutes`, and `MessageController`) with RAII-managed MySQL connections (`std::unique_ptr`).
* **Containerized & Cloud-Ready:** Standardized team onboarding using Docker Compose and VS Code Dev Containers (Ubuntu + Boost + CMake + MySQL 8.0), configured via environment variables for seamless local-to-AWS EC2 deployment.

### Project Architecture
* **Routing & Controllers (`routes/`, `MessageController`):** Modular Crow Blueprints handling HTTP requests, REST endpoints, and Mustache template rendering.
* **Domain Models & Database (`models/`, `database/`):** Encapsulates business logic and SQL persistence using RAII-managed MySQL connections (`std::unique_ptr`) across a 9-table normalized schema.
* **Authentication & Media Storage (`auth/`, `storage/`, `profile_pictures/`, `uploads/`):** Manages user session security, and local binary media storage for profile avatars and post/message attachments.
* **Frontend (`templates/`, `static/`):** Responsive UI built with HTML5, Tailwind CSS, and vanilla JavaScript.

### Tech Stack
* **Backend:** C++17, Crow Web Framework, Boost, MySQL Connector/C++, CMake
* **Database:** MySQL 8.0 (9-table normalized InnoDB schema with foreign key cascades & composite indexing)
* **Frontend:** HTML5, Tailwind CSS, JavaScript, Mustache Templates
* **DevOps & Infrastructure:** Docker, Docker Compose, VS Code Dev Containers, AWS EC2, Git
---
This README.md provides context on how to set up your development container.

**STEP 1: Install Docker Desktop**
* Install [Docker Desktop](https://www.docker.com/products/docker-desktop/) for your operating system.
  * *Note: This may take a few minutes as the boost library is fairly large.*
* Make sure that Docker Desktop is open and running on your machine.
* **Windows Users Only (WSL 2 Setup):**
  * Go to **Settings > General** and make sure **Use the WSL 2 based engine** is selected.
  * Go to **Settings > Resources > WSL Integration**, enable *Integration with my default distro*, and turn on **Ubuntu**.
* **macOS & Linux Users:** No WSL configuration is required—just open Docker Desktop.

* Before moving on to the next step, make sure the bottom-left corner of the Docker Desktop window says **Engine running**.
  * You don't have to do anything else, other than keep it open.

**STEP 2: Install VS Code Extension**
* Install the VS Code Extension: **`Dev Containers`** (published by Microsoft).

**STEP 3: Clone the Repository & Configure Environment Variables**
* Clone the repository, set up your local `.env` file, and open the project in VS Code:

```bash
git clone https://github.com/k-starkov/FairyPenguinRepository.git
cd FairyPenguinRepository
cp .devcontainer/.env.example .devcontainer/.env
code .
```

* *(Optional)* Open `.devcontainer/.env` and customize your port or database credentials before starting the container:
  ```env
  PORT=18080
  DB_URL=tcp://db:3306
  DB_USER=root
  DB_PASSWORD=your_local_password
  DB_NAME=vibenest_db
  ```
  * *Note: Never commit `.devcontainer/.env` to version control (it is already ignored in `.gitignore`).*
    
**STEP 4: Open in Container**
* As soon as the folder opens, VS Code will prompt you with a notification:

*"Folder contains a Dev Container configuration file. Reopen folder to develop in a container."*

1. Click **"Reopen in Container"**.
2. VS Code will configure your development environment. 

> [!NOTE]
> If you miss the pop-up notification,\
> press `Ctrl + Shift + P` (`Cmd + Shift + P` on Mac).\
> Type: **Dev Containers: Reopen in Container**, and press **Enter**


**This may take 5-10+ minutes depending on your internet connection.**
* *You only have to do this for the initial container setup.*\
* Boost Library is quite large;
  * It took approximately 5 minutes on my Desktop over ethernet.\
    and approximately 20-30 minutes on my Laptop over wifi.

Once loaded, your terminal prompt should change to:
```bash
vscode ➜ /workspace (main) $ 
```
If it doesn't automatically load your Ubuntu terminal press `Ctrl + Shift + ~` and it will open a new terminal (or click **Terminal > New Terminal**) to open one..

---
**Building & Running the Crow Backend**

1. Run the following command from **/workspace** to build the project:
   ```bash
   cmake -B build && cmake --build build
   ```
   * Ignore the `CMP0167` warning
2. After it successfully compiles, execute the backend binary:
   ```bash
   ./build/VibeNestBackend
   ```
3. Open your browser and navigate to: [http://localhost:18080](http://localhost:18080) *(or the custom `PORT` configured in your environment—for example, `PORT=80` when deploying to a cloud server like AWS EC2)*.

---

**Testing MySQL**

1. From inside your VS Code Dev Container terminal, initialize the database tables using `schema.sql`:
   ```bash
    mysql -h db -u root -p < database/schema.sql
   ```
2. Log into the MySQL instance via the command line:
   ```bash
    mysql -h db -u root -p
   ```

3. Enter the `DB_PASSWORD` you configured in `.devcontainer/.env` when prompted. 

4. To view the existing databases, run:
   ```sql
   SHOW DATABASES;
   ```

5. *(Optional)* If you want to connect from a desktop GUI like **MySQL Workbench** or **DBeaver** on your host machine, connect to `127.0.0.1` on port `3307`.

Congratulations, now you can work on the project.\
Feel free to close VS Code and Docker Desktop whenever you're done.\
Just make sure Docker Desktop is open and running the next time you launch the container.