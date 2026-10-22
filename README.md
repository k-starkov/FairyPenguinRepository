This README.md provides context on how to set up your development container.

**STEP 1: Install Docker Desktop**
* Install Docker Desktop for your operating system.
  * *Note: This may take a few minutes as the boost library is fairly large.*
* Make sure that Docker Desktop is open and running on your machine.
  * You may have to enable WSL in your Docker Desktop settings.
  * Go to settings,
    * Scroll down to **Choose how to run Docker containers.**
    * Make sure **WLS2** is selected.
  * Go to **Resources** on the __Left__, side panel.
    * Click **WSL Integration**,
    * *Enable Integration with my default distro* and turn on **Ubuntu**.

* Before moving on to the next step, make sure at the bottom left of the\
  Docker Desktop window, it says **Engine running**
  * You don't have to do anything else, other than keep it open.

**STEP 2: Install VS Code Extension**
* Install the VS Code Extension: **`Dev Containers`** (published by Microsoft).

**STEP 3: Clone the Repository**
* Clone the repository and open it in VS Code:

```bash
git clone https://github.com/k-starkov/FairyPenguinRepository.git
cd FairyPenguinRepository
code .
```
    
**STEP 4: Open in Container**
* As soon as the folder opens, VS Code will prompt you with a notification:

*"Folder contains a Dev Container configuration file. Reopen folder to develop in a container."*

1. Click **"Reopen in Container"**.
2. VS Code will configure your development environment. 

> [!NOTE]
> If you miss the pop-up notification,\
> press `Ctrl + Shift + P` (`Cmd + Shift + P` on Mac).\
> Type: **Dev Containers: Reopen in Container**, and press **Enter**.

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

**Testing the Crow "Hello World" SimpleApp**

1. Run the following command from **/backend** to build the project:
   ```bash
   cmake -B build && cmake --build build
   ```
   * Ignore the `CMP0167` warning
2. After it successfully compiles the small Crow *"hello world"* app, execute the backend binary:
   ```bash
   ./build/VibeNestBackend
   ```
3. Open your browser and navigate to: [http://localhost:18080](http://localhost:18080)

---

**Testing MySQL**

1. Log into the MySQL instance via the command line:
   ```bash
   mysql -h 127.0.0.1 -u root -p
   ```
2. Enter the password when prompted. 
   * *Note: The password is explicitly defined inside your `docker-compose.yml` file.*
3. To view the existing databases, run:
   ```sql
   SHOW DATABASES;
   ```

Congratulations, now you can work on the project.\
Feel free to close out of VS Code, followed by Docker Desktop, freely.\
In order to work in this container, ensure that you have\
Docker Desktop open and running.
