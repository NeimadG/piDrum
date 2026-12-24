import tkinter as tk

root = tk.Tk()
root.title("Test WSL")
root.geometry("300x120")

tk.Label(root, text="Interface OK sous WSL 2").pack(pady=15)
tk.Button(root, text="Fermer", command=root.destroy).pack()

root.mainloop()