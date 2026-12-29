# CMPL server

A model can be solved on a CMPL server instead of the local computer. This is useful for large models, and for computers on which no solver is available. The [CmplServer](https://github.com/MikeSteglich/CmplServer) is a separate program that you can install on your own server. CMPL, pyCMPL and Cmpl Studio can use it.

## Access to a server

You need the address of the server and an API key. The key is a kind of password that shows the server who you are. You get both from the operator of the server.

### Storing the key

The key is stored once on your computer. After that, CMPL finds it by itself. In this example, `https://cmpl.example.org` is the address of the server:

```text
cmpl -url https://cmpl.example.org -save-key
```

CMPL asks for the key:

```text
API key for https://cmpl.example.org (is not displayed):
```

Paste or type the key and press Enter. The line stays empty while you do this, so that nobody can read the key on the screen. If everything is correct, CMPL answers:

```text
The server accepts the key.
Key stored in /home/anna/.cmpl3/servers
Default server for -onServer: https://cmpl.example.org
```

This is what happens:

1. CMPL sends the key to the server to check it.
2. If the server accepts the key, CMPL stores it in a [file in your home folder](#the-file-servers). A key that was already stored for this server is replaced.
3. If there is no default server yet, this server becomes the default server. The last line of the answer is only shown for the default server.

Other answers are possible:

| Message | Meaning |
|---|---|
| `error: the key is not stored: the API key is invalid` | The server does not know the key. Nothing is changed, a key stored before is kept. Run the command again and check that the key has been copied completely. |
| `error: an API key contains no spaces` | The input contains a space, for example because more than the key was copied. Nothing is changed. |
| `The key could not be checked: ...` | The server cannot be reached at the moment, or the address is wrong. The key is stored nevertheless. Check the address in the message. |

### Using the stored key

From now on, a model is solved on the server without entering the key:

```text
cmpl first.cmpl -onServer
```

`-onServer` uses the default server. You can store the keys of several servers, each with its own command. `-url` selects one of them:

```text
cmpl first.cmpl -url https://other.example.org
```

If no key is stored for a server, the server rejects the model with the message `the API key is missing`.

### Replacing and deleting a key

To replace a key, for example because it has expired, store the new one with the same command.

To delete a key, run the command again and press Enter without entering anything. CMPL asks before it deletes the key:

```text
cmpl -url https://cmpl.example.org -save-key
API key for https://cmpl.example.org (is not displayed):
Delete the stored key for https://cmpl.example.org? (y/N): y
Key deleted in /home/anna/.cmpl3/servers
```

Only `y` or `yes` deletes the key. With any other answer, or if you only press Enter again, the stored key is kept. If no key is stored for the server, CMPL says so and does nothing.

In a script, the input can also come from a file or a pipe. CMPL then does not ask, and an empty input deletes the key at once.

If the server was the default server, there is no default server afterwards. Select another one with `-default-server`.

### Overview of the commands

| Command | Meaning |
|---|---|
| `cmpl -url <server> -save-key` | Asks for the key for this server and stores it. An empty input deletes the stored key, after a question. |
| `cmpl -save-key` | The same for the default server |
| `cmpl -default-server` | Shows the default server |
| `cmpl -url <server> -default-server` | Makes this server the default server |

If the address contains no protocol, CMPL uses `https://`. With `http://`, the model, the data and the key are transferred unencrypted. Use it only for tests on your own computer or in a local network.

### The file servers

The keys are stored in the file `.cmpl3/servers` in the home folder of the user (Windows: `%USERPROFILE%\.cmpl3\servers`). On macOS and Linux, only the user can read this file. It contains one line per server and one line for the default server:

```text
https://cmpl.example.org <API key>
https://other.example.org <API key>
default https://cmpl.example.org
```

A key is only sent to the server for which it is stored.

### The environment variable CMPL_API_KEY

If the environment variable `CMPL_API_KEY` is set, CMPL uses this key instead of a stored one, whichever server is selected. This is intended for scripts and for computers on which no key should be stored. A key cannot be given as an option, because other users of the computer could then see it.

## Solving a model on a server

```text
cmpl first.cmpl -onServer
cmpl first.cmpl -url https://other.example.org
```

`-onServer` uses the default server and `-url` another server for this run. If both are given, `-url` is used.

`-onServer` can also be set in the header of the model:

```text
%onServer
```

`-no-onServer` on the command line then solves the model on the local computer. The address of a server is not allowed in the header: `%url` is an error. A model from somebody else can therefore not send your data to an unknown server.

What happens where:

- **On the local computer:** CMPL reads the model, all included files and the [CmplData](10-cmpldata.md) and [Excel](11-xlsdata.md) files. It also writes the solution report and all result files, and the solution into the Excel file.
- **On the server:** The CMPL code is executed, the model is generated and solved. The messages of CMPL and of the solver are shown while the server is working.

The options of the solver, the options for the generation of the model and the [export of the model](12-command-line.md#export-of-the-model) work as on the local computer. The exported file is written to the local computer. The [formats of the result files](15-reports.md) are the same.

If you interrupt CMPL with Ctrl+C, the problem on the server is cancelled. If the connection is lost for a short time, CMPL tries again for up to two minutes.

### Solvers

The operator decides which solvers the server offers. Usually these are at least HiGHS and SCIP. If a solver is not available, the message names the others:

```text
option solver: the server does not offer the solver cbc, only HIGHS, SCIP
```

The [solvers installed by the user](13-solvers.md#using-your-own-solvers) are only used on the local computer.

## Limits

The operator can set limits for the whole server and for single keys. These are the default values:

| Limit | Default |
|---|---|
| Time per problem | 600 seconds |
| Open problems per key, waiting or running | 3 |
| Open problems of all keys | 50 |
| Processor cores per problem | 2 |
| Memory per process | 4096 MB |
| Size of the model and the data | 20 MB |
| Size of the solution and the exported files | 100 MB |

If all places are taken, the problem waits in a queue and CMPL shows `Waiting for a free place on the server`. A problem that exceeds the time limit is stopped without a solution. To get the best solution found so far, set a time limit of the solver that is shorter, for example `%opt highs time_limit=300`.

The number of requests per day and the validity of a key can also be limited. Each problem runs separately from all others and has no access to other files or to the network.

## Versions

CMPL and the server do not need to have the same version. Each of them knows the oldest version of the other one that it can work with. If the server is too old, CMPL reports this before it sends the model, and the operator has to update the server. If CMPL is too old, please install a newer version.

If a model fails on a server with an older or a different version of CMPL, a warning names both versions. This can be the cause of the error, for instance if the model uses an element of the language that the server does not know yet.

## Frequent messages

| Message | Remedy |
|---|---|
| `there is no default CMPL server for -onServer` | Store a server with `cmpl -url <server> -save-key` |
| `the API key is missing` | Store the key for this server |
| `the API key is invalid` | Check the key and the variable `CMPL_API_KEY`, which goes before a stored key |
| `option -url is not allowed in the cmpl header` | Remove `%url` from the model and use `-url` on the command line or `%onServer` |
| `no connection to <server>` | Check the address and the network |
| `time limit exceeded` | Simplify the model, set a time limit of the solver or ask the operator for a higher limit |

## Setting up a server

The CmplServer runs on Linux (Ubuntu or Debian). A script installs it together with CMPL, HiGHS, SCIP and the web version of Cmpl Studio. The [setup guide](https://github.com/MikeSteglich/CmplServer/blob/main/deploy/README.md) describes the script, the administration of the API keys and the settings.

Other programs can use the server as well. It has a REST interface with JSON, which is described in the [interface documentation](https://github.com/MikeSteglich/CmplServer/blob/main/docs/api.md).
