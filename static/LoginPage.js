let form = document.getElementById("login-form");

form.onsubmit = async function(event) {
    event.preventDefault();

    let email = document.getElementById("email").value;
    let password = document.getElementById("password").value;

    let user = {
        email_address: email,
        password_hash: password
    };

    try {
        let response = await fetch("/api/login", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(user)
        });

        let result = await response.json();

        if (result.success) {
            alert("Login successful!");
             window.location.href = "homePage.html";
        } else {
            alert(result.message || "Invalid email or password");
        }

    } catch (error) {
        alert("Cannot connect to the server");
    }
};

// Add toggle for light/dark mode button
let lightDarkMode = document.getElementById("lightDarkModeButton");
lightDarkMode.addEventListener("click", () => {
    document.documentElement.classList.toggle("dark");

    if (document.documentElement.classList.contains("dark")) {
        localStorage.setItem("theme", "dark");
    } else {
        localStorage.setItem("theme", "light");
    }
});