#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <string.h>

/*

	Terminal Color Codes

	30	Black	90	Bright Black
	31	Red		91	Bright Red
	32	Green	92	Bright Green
	33	Yellow	93	Bright Yellow
	34	Blue	94	Bright Blue
	35	Magenta	95	Bright Magenta
	36	Cyan	96	Bright Cyan
	37	White	97	Bright White

*/

enum class consoleColor : int
{
	White = 97,
	Green = 92,
	Yellow = 93,
	Red = 91,
	Blue = 94
};

enum class gitUpdaterCommand
{
	list,
	update
};

void setColor(consoleColor textColor)
{
	std::cout << "\033[" << (int)textColor << "m";
}

void log(const char* message)
{
	std::cout << message << std::endl;
}

void log(const std::string& message)
{
	log(message.c_str());
}

void logColor(const consoleColor& color, const char* message)
{
	setColor(color);
	std::cout << message << std::endl;
	setColor(consoleColor::White);
}

void logColor(const consoleColor& color, const std::string& message)
{
	logColor(color, message.c_str());
}

int printHelp()
{
	log("git-updater [directory] [option]");
	log("");
	log("directory:  Working directory for the updater to recurse");
	log("option:     -list, -update");
	log("\t    -list:    List all git repositories (recursively) in this working directory");
	log("\t    -update:  Runs a git pull command for each repostiory");

	return -1;
}

int callSystem(const char* command)
{
	// Reset output color
	setColor(consoleColor::White);

	try
	{
		return system(command);
	}
	catch (std::exception& ex)
	{
		logColor(consoleColor::Red, ex.what());
		return -1;
	}
}

int gitCommandRecurse(const std::filesystem::path& path, gitUpdaterCommand command)
{
	int error = 0;
	int nextError = 0;

	if (!std::filesystem::exists(path))
		return -1;

	for (auto const& dirEntry : std::filesystem::directory_iterator{ path })
	{
		// NOT SURE WHY
		if (!dirEntry.exists())
			continue;

		// {individual library folder}
		if (dirEntry.is_directory())
		{
			// .git
			if (dirEntry.path().filename().string() == ".git")
			{
				switch (command)
				{
				case gitUpdaterCommand::list:
					logColor(consoleColor::Yellow, "Git Repository:  " + path.filename().string());
					break;
					
				case gitUpdaterCommand::update:
				{
					logColor(consoleColor::Yellow, "Git Repository Update:  " + path.filename().string());

					// Set Working Direcotry
					std::filesystem::path pathSave = std::filesystem::current_path();
					
					std::filesystem::current_path(path);
					nextError = callSystem("git pull");
					std::filesystem::current_path(pathSave);

					if (nextError != 0)
						logColor(consoleColor::Red, "Error updating " + path.filename().string());

					else
						logColor(consoleColor::Yellow, "Git update successful for " + path.filename().string());

					error |= nextError;
				}
					break;

				default:
					logColor(consoleColor::Red, "Unhandled git command");
					return -1;
				}
			}
				

			// -> recurse
			else
				gitCommandRecurse(dirEntry, command);
		}
	}

	return error;
}

int gitList(const std::filesystem::path& path)
{
	return gitCommandRecurse(path, gitUpdaterCommand::list);
}

int gitUpdate(const std::filesystem::path& path)
{
	return gitCommandRecurse(path, gitUpdaterCommand::update);
}

int main(int argc, char* argv[], char* envp[])
{
	// Arguments:
	//
	// Index 0:  Executable (by default)
	// Index 1:  Working Directory
	// Index 2:  Option
	//
	
	if (argc > 1)
	{
		// Set Working Directory
		std::filesystem::current_path(argv[1]);
	}

	if (argc > 2)
	{
		if (std::strcmp(argv[2], "-list") == 0)
			return gitList(std::filesystem::current_path().string());

		else if (std::strcmp(argv[2], "-update") == 0)
			return gitUpdate(std::filesystem::current_path().string());

		else
			return printHelp();
	}

	return printHelp();
}