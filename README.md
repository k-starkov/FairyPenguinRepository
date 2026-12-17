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
> (or click **Terminal > New Terminal**) to open one..


**This may take 5-10+ minutes depending on your internet connection.**
* *You only have to do this for the initial container setup.*\
* Boost Library is quite large;
  * It took approximately 5 minutes on my Desktop over ethernet.\
    and approximately 20-30 minutes on my Laptop over wifi.

Once loaded, your terminal prompt should change to:
```bash
vscode ➜ /workspace/backend (main) $ 
```
\If it doesn't automatically load your Ubuntu terminal\
press `Ctrl + Shift + ~` and it will open a new terminal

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

1. From inside your VS Code Dev Container terminal, log into the MySQL container using the service host `db`:
   ```bash
   mysql -h db -u root -p
   ```

2. Enter the `DB_PASSWORD` you configured in `.devcontainer/.env` when prompted. 

3. To view the existing databases, run:
   ```sql
   SHOW DATABASES;
   ```

4. *(Optional)* If you want to connect from a desktop GUI like **MySQL Workbench** or **DBeaver** on your host machine, connect to `127.0.0.1` on port `3307`.

Congratulations, now you can work on the project.\
Feel free to close VS Code and Docker Desktop whenever you're done.\
Just make sure Docker Desktop is open and running the next time you launch the container.