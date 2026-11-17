

let form = document.getElementById("signup-form");

form.onsubmit = async function(event) {
    event.preventDefault();
        

    let firstName = document.getElementById("firstName").value;
    let lastName = document.getElementById("lastName").value;
    let email = document.getElementById("email").value;
    let password = document.getElementById("password").value;
    let confirmPassword = document.getElementById("confirmPassword").value;

    if (password !== confirmPassword) {
        alert("Passwords do not match");
        return;
    }

    let user = {
        given_name: firstName,
        surname: lastName,
        email_address: email,
        password_hash: password
    };

    try {
        let response = await fetch("/user/register", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(user)
        });

        if (response.status === 201) {
            alert("Account created successfully!");
            window.location.href = "/";
        } else {
            let errorMessage = await response.text();
            alert(errorMessage);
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