# Computer Networks: Auction System

Project for the **Computer Networks (RC)** course at Instituto Superior Técnico, 2023/2024.

An online **auction system** written in **C** with the sockets API. It has two programs:

- **Auction Server (`as`):** stores users and auctions on disk, and answers requests over **UDP** (short requests such as login, listing auctions or showing an auction's record) and **TCP** (requests that carry files or need reliable delivery, such as opening an auction with an image, bidding or downloading an auction's image).
- **User (`user`):** a command-line client for registering and logging in, opening and closing auctions, bidding, and checking your auctions, your bids and any auction's history.

Both sides follow a custom text protocol defined by the course, with a three-letter code for each request and reply.

The repository also includes the small TCP and UDP client/server examples we started from, in `simpleExamples_TCP-UDP/`.
