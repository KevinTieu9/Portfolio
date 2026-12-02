/*
 * Authenticator.cs
 * CS 346 — Multi-Connection Chat
 *
 * Author: Kevin Tieu
 *
 * Listens for new clients, checks credentials, and registers users.
 */

using ChatServer.Library.Logging;
using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;

namespace ChatServer.Library
{
    public class Authenticator
    {
        public int ListenPort { get; set; }
        public bool IsRunning { get; private set; }
        public ILogger Logger { get; set; }
        public Server Server { get; set; }

        /*
         * Authenticator
         * Create an authenticator object. The listen port and server reference
         * are set later by the server.
         *
         * return nothing
         */
        public Authenticator()
        {
        }

        /*
         * Run
         * Listen on the authentication port. For each new client, read the
         * username and password, check them, and add the user to the active list.
         * Keep doing this until the server is stopped.
         */
        public void Run()
        {
            IsRunning = true;
            TcpListener listener = new TcpListener(IPAddress.Any, ListenPort);
            listener.Start();
            while (IsRunning)
            {
                Logger.Log("Authenticator waiting for connection on port {0}...", ListenPort);
                TcpClient client = null;
                try
                {
                    client = listener.AcceptTcpClient();

#if DEBUG == false
                    //timeouts affect debugging when stepping through code
                    client.ReceiveTimeout = 5000;
#endif

                }
                catch (Exception ex)
                {
                    Logger.Log("Could not accept TCP client: {0}", ex.Message);
                    continue;
                }
                Logger.Log("Authenticator accepting client: {0}", client.Client.RemoteEndPoint);

                BinaryReader reader = null;
                BinaryWriter writer = null;
                try
                {
                    BufferedStream stream = new BufferedStream(client.GetStream());
                    reader = new BinaryReader(stream);
                    writer = new BinaryWriter(stream);

                    //grab auth string
                    int userNameLength = IPAddress.NetworkToHostOrder(reader.ReadInt32());
                    if (userNameLength < 1 || userNameLength > 64)
                    {
                        Logger.Log("Rejected username length {0}", userNameLength);
                        continue;
                    }
                    byte[] userNameBytes = reader.ReadBytes(userNameLength);
                    string userName = Encoding.UTF8.GetString(userNameBytes);

                    int passwordLength = IPAddress.NetworkToHostOrder(reader.ReadInt32());
                    if (passwordLength < 1 || passwordLength > 128)
                    {
                        Logger.Log("Rejected password length {0}", passwordLength);
                        continue;
                    }
                    byte[] passwordBytes = reader.ReadBytes(passwordLength);
                    string password = Encoding.UTF8.GetString(passwordBytes);

                    // Simple credential check (course-level stand-in for a real store).
                    if (userName.Length == 0 || password != "secret")
                    {
                        Logger.Log("Authentication failed for user {0}", userName);
                        continue;
                    }

                    //assign access key
                    string address = ((IPEndPoint)client.Client.RemoteEndPoint).Address.ToString();
                    ChatUser user = new ChatUser() {
                        Address = address,
                        AuthString = GenerateAccessKey(),
                        Name = userName
                    };
                    lock (Server.UsersLock)
                    {
                        Server.ActiveUsers[user.AuthString] = user;
                    }

                    //return access key to client
                    writer.Write(IPAddress.HostToNetworkOrder(user.AuthString.Length));
                    writer.Write(Encoding.UTF8.GetBytes(user.AuthString));
                    Server.BroadcastUserList();

                }
                catch (Exception ex)
                {
                    Logger.Log("Authenticator exception handling client {0}, {1}: ", client.Client.RemoteEndPoint, ex.Message);
                }
                finally
                {
                    Logger.Log("Authenticator done handling client {0}", client.Client.RemoteEndPoint);
                    reader.Close();
                    writer.Close();
                    if (client != null)
                    {
                        client.Close();
                    }
                }
            }
        }

        /*
         * GenerateAccessKey
         * Create a random 32-byte access key and return it as a Base64 string.
         *
         * return the Base64-encoded access key
         */
        public static string GenerateAccessKey()
        {
            var key = new byte[32];
            using (var generator = RandomNumberGenerator.Create())
            {
                generator.GetBytes(key);
            }
            return Convert.ToBase64String(key);
        }
    }
}
